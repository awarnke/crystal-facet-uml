/* File: io_data_file.c; Copyright and License: see below */

#include "io_data_file.h"
#include "io_exporter.h"
#include "io_file_format.h"
#include "io_importer.h"
#include "io_import_mode.h"
#include "entity/data_head.h"
#include "entity/data_head_key.h"
#include "storage/data_database_head.h"
#include "u8dir/u8dir_file.h"
#include "u8stream/universal_file_input_stream.h"
#include "u8stream/universal_null_output_stream.h"
#include "u8stream/universal_output_stream.h"
#include "u8/u8_trace.h"
#include "u8/u8_log.h"
#include "u8/u8_u64.h"
#include <assert.h>

static const char *IO_DATA_FILE_TEMP_EXT = ".tmp-cfu";
static const char *IO_DATA_FILE_JSON_EXT = ".cfu";

void io_data_file_init ( io_data_file_t *this_ )
{
    U8_TRACE_BEGIN();

    data_database_init( &((*this_).database) );
    ctrl_controller_init( &((*this_).controller), &((*this_).database) );

    (*this_).json_file_name
        = utf8stringbuf_new( (*this_).private_json_file_name_buffer, sizeof((*this_).private_json_file_name_buffer) );
    utf8stringbuf_clear( &((*this_).json_file_name) );

    (*this_).db_file_name
        = utf8stringbuf_new( (*this_).private_db_file_name_buffer, sizeof((*this_).private_db_file_name_buffer) );
    utf8stringbuf_clear( &((*this_).db_file_name) );

    (*this_).auto_writeback_to_json = false;
    (*this_).delete_db_when_finished = false;
    (*this_).sync_revision = DATA_REVISION_VOID;

    U8_TRACE_END();
}

void io_data_file_destroy ( io_data_file_t *this_ )
{
    U8_TRACE_BEGIN();

    ctrl_controller_destroy( &((*this_).controller) );
    data_database_destroy( &((*this_).database) );

    U8_TRACE_END();
}

u8_error_t io_data_file_open ( io_data_file_t *this_,
                               const char* requested_file_path,
                               bool read_only,
                               data_stat_t *io_stat,
                               u8_error_info_t *out_err_info )
{
    U8_TRACE_BEGIN();
    assert( requested_file_path != NULL );
    assert( io_stat != NULL );
    assert( out_err_info != NULL );
    u8_error_info_init_void( out_err_info );
    const utf8stringview_t req_file_path = UTF8STRINGVIEW_STR(requested_file_path);
    utf8stringview_t req_file_parent;
    utf8stringview_t req_file_name;
    utf8stringview_t req_file_basename;
    utf8stringview_t req_file_extension;
    io_data_file_private_split_path( this_, &req_file_path, &req_file_parent, &req_file_name );
    io_data_file_private_split_extension( this_, &req_file_name, &req_file_basename, &req_file_extension );

    const bool temp_requested = utf8string_ends_with_str( requested_file_path, IO_DATA_FILE_TEMP_EXT );
    bool is_json;
    const u8_error_t file_not_readable = io_data_file_private_guess_db_type( this_, requested_file_path, &is_json );
    u8_error_t err = U8_ERROR_NONE;

    if ( file_not_readable != U8_ERROR_NONE )
    {
        if (( temp_requested )||( ! is_json ))
        {
            U8_LOG_EVENT( "rejecting to create a new database based on a given tmp-cfu filename..." );
            U8_TRACE_INFO( "CASE: use temp db file that does not exist, is not accessible or has wrong format" );
            /* This request happens when the user selected the .tmp-cfu file of an already open database. */
            /* When the database has been closed, the .tmp-cfu file vanishes and now cannot be found anymore. */
            (*this_).auto_writeback_to_json = false;
            (*this_).delete_db_when_finished = false;

            err |= utf8stringbuf_copy_view( &((*this_).json_file_name), &req_file_parent );
            err |= utf8stringbuf_append_view( &((*this_).json_file_name), &req_file_basename );
            err |= utf8stringbuf_append_str( &((*this_).json_file_name), IO_DATA_FILE_JSON_EXT );

            err |= utf8stringbuf_copy_str( &((*this_).db_file_name), requested_file_path );

            U8_TRACE_INFO_STR( "json_file_name:", utf8stringbuf_get_string( &((*this_).json_file_name) ) );
            U8_TRACE_INFO_STR( "db_file_name:  ", utf8stringbuf_get_string( &((*this_).db_file_name) ) );

            /* do not open a non-existing .tmp-cfu file */
            err = U8_ERROR_FILE_ALREADY_REMOVED;

            /* new file is not in sync by definition */
            (*this_).sync_revision = DATA_REVISION_VOID;
        }
        else
        {
            U8_LOG_EVENT( "creating a new database based on a given json filename (cfu)..." );
            U8_TRACE_INFO( "CASE: use json file that does not exist or is not accessible" );
            /* A new json file shall be created */
            (*this_).auto_writeback_to_json = true;
            (*this_).delete_db_when_finished = true;
            err |= utf8stringbuf_copy_str( &((*this_).json_file_name), requested_file_path );

            err |= utf8stringbuf_copy_view( &((*this_).db_file_name), &req_file_parent );
            err |= utf8stringbuf_append_view( &((*this_).db_file_name), &req_file_basename );
            err |= utf8stringbuf_append_str( &((*this_).db_file_name), IO_DATA_FILE_TEMP_EXT );

            U8_TRACE_INFO_STR( "json_file_name:", utf8stringbuf_get_string( &((*this_).json_file_name) ) );
            U8_TRACE_INFO_STR( "db_file_name:  ", utf8stringbuf_get_string( &((*this_).db_file_name) ) );

            const bool temp_exists = u8dir_file_is_regular_file( utf8stringbuf_get_string( &((*this_).db_file_name) ) );
            if ( temp_exists )
            {
                err |= U8_ERROR_LOCKED_BY_TEMP_FILE;
            }
            else
            {
                err |= data_database_open( &((*this_).database), utf8stringbuf_get_string( &((*this_).db_file_name) ) );
                if ( err == U8_ERROR_NONE )
                {
                    err |= data_database_head_reader_init( &((*this_).temp_db_head_reader), &((*this_).database) );
                    data_database_head_init( &((*this_).temp_db_head), &((*this_).database) );
                }
            }

            /* new file is not in sync by definition */
            (*this_).sync_revision = DATA_REVISION_VOID;
        }
    }
    else
    {
        if ( temp_requested )
        {
            U8_LOG_EVENT( "opening an existing database based on a given tmp-cfu filename..." );
            U8_TRACE_INFO( "CASE: use existing temp file" );
            /* A temporary sqlite file shall be used and later be exported to json */
            (*this_).auto_writeback_to_json = true;
            (*this_).delete_db_when_finished = true;
            err |= utf8stringbuf_copy_view( &((*this_).json_file_name), &req_file_parent );
            err |= utf8stringbuf_append_view( &((*this_).json_file_name), &req_file_basename );
            err |= utf8stringbuf_append_str( &((*this_).json_file_name), IO_DATA_FILE_JSON_EXT );

            err |= utf8stringbuf_copy_str( &((*this_).db_file_name), requested_file_path );

            U8_TRACE_INFO_STR( "json_file_name:", utf8stringbuf_get_string( &((*this_).json_file_name) ) );
            U8_TRACE_INFO_STR( "db_file_name:  ", utf8stringbuf_get_string( &((*this_).db_file_name) ) );

            err |= data_database_open( &((*this_).database), utf8stringbuf_get_string( &((*this_).db_file_name) ) );
            if ( err == U8_ERROR_NONE )
            {
                err |= data_database_head_reader_init( &((*this_).temp_db_head_reader), &((*this_).database) );
                data_database_head_init( &((*this_).temp_db_head), &((*this_).database) );
            }

            /* temp file is not in sync by definition */
            (*this_).sync_revision = DATA_REVISION_VOID;

            /* Reading the DATA_HEAD_KEY_DATA_FILE_NAME from the just opened (*this_).db_file_name */
            /* If found, update (*this_).json_file_name */
            if ( err == U8_ERROR_NONE )
            {
                data_head_t head;
                u8_error_t key_err = data_database_head_reader_get_head_by_key( &((*this_).temp_db_head_reader),
                                                                                DATA_HEAD_KEY_FILE_NAME,
                                                                                &head
                                                                              );
                if ( key_err == U8_ERROR_NONE )
                {
                    /* case: recovery after abnormal program termination */
                    U8_TRACE_INFO_STR( "json_file_name (updated):", data_head_get_value_const( &head ) );
                    /* set the json_file_name to the read head value */
                    err |= utf8stringbuf_copy_view( &((*this_).json_file_name), &req_file_parent );
                    err |= utf8stringbuf_append_str( &((*this_).json_file_name), data_head_get_value_const( &head ) );
                }
            }
        }
        else if ( is_json )
        {
            U8_LOG_EVENT( "opening an existing database based on a given json filename (cfu)..." );
            U8_TRACE_INFO_STR( "CASE: use existing json file ", read_only ? "read_only" : "writeable" );
            /* An existing json file shall be used */
            (*this_).auto_writeback_to_json = ( ! read_only );
            (*this_).delete_db_when_finished = true;
            err |= utf8stringbuf_copy_str( &((*this_).json_file_name), requested_file_path );

            err |= utf8stringbuf_copy_view( &((*this_).db_file_name), &req_file_parent );
            err |= utf8stringbuf_append_view( &((*this_).db_file_name), &req_file_basename );
            err |= utf8stringbuf_append_str( &((*this_).db_file_name), IO_DATA_FILE_TEMP_EXT );

            U8_TRACE_INFO_STR( "json_file_name:", utf8stringbuf_get_string( &((*this_).json_file_name) ) );
            U8_TRACE_INFO_STR( "db_file_name:  ", utf8stringbuf_get_string( &((*this_).db_file_name) ) );

            /* Do not open the database if a temp file exists --> U8_ERROR_LOCKED_BY_TEMP_FILE */
            const bool temp_exists = u8dir_file_is_regular_file( utf8stringbuf_get_string( &((*this_).db_file_name) ) );
            if ( temp_exists )
            {
                U8_LOG_ERROR("The temporary database file already exists, which indicates a running crystal-facet-uml.")
                (*this_).auto_writeback_to_json = false;
                (*this_).delete_db_when_finished = false;
                (*this_).sync_revision = DATA_REVISION_VOID;
                err |= U8_ERROR_LOCKED_BY_TEMP_FILE;
            }
            else
            {
                err |= data_database_open( &((*this_).database), utf8stringbuf_get_string( &((*this_).db_file_name) ) );
                if ( err == U8_ERROR_NONE )
                {
                    err |= data_database_head_reader_init( &((*this_).temp_db_head_reader), &((*this_).database) );
                    data_database_head_init( &((*this_).temp_db_head), &((*this_).database) );
                }
                if ( err != U8_ERROR_NONE )
                {
                    U8_LOG_ERROR("An error occurred at creating a temporary database file, possibly the parent directory is read-only.")
                    U8_LOG_WARNING("Changes will not be written back to not accidentally overwrite the data source")
                    (*this_).auto_writeback_to_json = false;
                    (*this_).delete_db_when_finished = true;  /* do not keep .tmp-cfu file, it was not successfully created anyhow */

                    /* temp file is not in sync because import not possible */
                    (*this_).sync_revision = DATA_REVISION_VOID;
                }
            }

            if ( err == U8_ERROR_NONE )
            {
                /* import */
                err |= io_data_file_private_import( this_,
                                                    utf8stringbuf_get_string( &((*this_).json_file_name) ),
                                                    io_stat,
                                                    out_err_info
                                                  );

                if ( err != U8_ERROR_NONE )
                {
                    data_database_head_destroy( &((*this_).temp_db_head) );
                    err |= data_database_head_reader_destroy( &((*this_).temp_db_head_reader) );
                    err |= data_database_close( &((*this_).database) );

                    U8_LOG_ERROR("An error occurred at reading a json file")
                    u8dir_file_remove( utf8stringbuf_get_string( &((*this_).db_file_name) ) );  /* ignore possible additional errors */
                    U8_LOG_WARNING("Changes will not be written back to not accidentally overwrite the data source")
                    (*this_).auto_writeback_to_json = false;
                    (*this_).delete_db_when_finished = false;  /* .tmp-cfu file was just deleted */
                    /* file is not in sync with closed db */
                    (*this_).sync_revision = DATA_REVISION_VOID;
                }
                else
                {
                    (*this_).sync_revision = data_database_get_revision( &((*this_).database) );
                    U8_TRACE_INFO_INT( "sync_revision", (*this_).sync_revision );

                    /* update head data */
                    {
                        /* DATA_HEAD_KEY_DATA_FILE_NAME */
                        data_head_t head1;
                        const char *const requested_file_name = utf8stringview_get_start( &req_file_name );  /* This view is null terminated */
                        data_head_init_new( &head1, DATA_HEAD_KEY_FILE_NAME, requested_file_name );
                        err |= data_database_head_create_value( &((*this_).temp_db_head), &head1, NULL );
                        data_head_destroy( &head1 );
                        U8_TRACE_INFO_STR( "io_data_file_open/DATA_FILE_NAME", requested_file_name );

                        /* DATA_HEAD_KEY_DATA_FILE_LAST_SYNC_MOD_TIME */
                        uint64_t mod_time;
                        u8_error_t mtime_err = u8dir_file_get_modification_time( requested_file_path, &mod_time );
                        if ( mtime_err == U8_ERROR_NONE )
                        {
                            u8_u64_hex_t hex_time;
                            u8_u64_get_hex( mod_time, &hex_time );
                            data_head_t head2;
                            data_head_init_new( &head2, DATA_HEAD_KEY_FILE_LAST_SYNC_MOD_TIME, &(hex_time[0]) );
                            err |= data_database_head_create_value( &((*this_).temp_db_head), &head2, NULL );
                            data_head_destroy( &head2 );
                            U8_TRACE_INFO_STR( "io_data_file_open/DATA_FILE_LAST_SYNC_MOD_TIME", &(hex_time[0]) );
                        }
                    }

                    /* restore revision to the one that is stored in the undo redo list */
                    data_database_set_revision( &((*this_).database), (*this_).sync_revision );
                }
            }
        }
        else
        {
            U8_LOG_EVENT( "opening an existing database based on an old sqlite3 filename (cfu1)..." );
            U8_TRACE_INFO( "CASE: use existing sqlite file, auto-convert it to json" );
            /* An old sqlite file shall be used, this is automatically converted to json */
            (*this_).auto_writeback_to_json = true;
            (*this_).delete_db_when_finished = true;
            err |= utf8stringbuf_copy_view( &((*this_).json_file_name), &req_file_parent );
            err |= utf8stringbuf_append_view( &((*this_).json_file_name), &req_file_basename );
            err |= utf8stringbuf_append_str( &((*this_).json_file_name), IO_DATA_FILE_JSON_EXT );

            err |= utf8stringbuf_copy_str( &((*this_).db_file_name), requested_file_path );

            U8_TRACE_INFO_STR( "json_file_name:", utf8stringbuf_get_string( &((*this_).json_file_name) ) );
            U8_TRACE_INFO_STR( "db_file_name:  ", utf8stringbuf_get_string( &((*this_).db_file_name) ) );

            err |= data_database_open( &((*this_).database), utf8stringbuf_get_string( &((*this_).db_file_name) ) );
            if ( err == U8_ERROR_NONE )
            {
                err |= data_database_head_reader_init( &((*this_).temp_db_head_reader), &((*this_).database) );
                data_database_head_init( &((*this_).temp_db_head), &((*this_).database) );
            }
            /* error handling is missing here, but this case "old sqlite3" is to be deleted anyhow */

            /* old file is not in sync to force conversion to json */
            (*this_).sync_revision = DATA_REVISION_VOID;
        }
    }

    U8_TRACE_END_ERR( err );
    return err;
}

u8_error_t io_data_file_close ( io_data_file_t *this_ )
{
    U8_TRACE_BEGIN();

    u8_error_t result = U8_ERROR_NONE;

    if ( (*this_).auto_writeback_to_json && ( ! io_data_file_is_in_sync( this_ ) ) )
    {
        U8_TRACE_INFO( "CASE: auto_writeback_to_json == true" );
        result |= io_data_file_private_export( this_, utf8stringbuf_get_string( &((*this_).json_file_name) ) );
    }

    if ( data_database_is_open( &((*this_).database) ) )
    {
        data_database_head_destroy( &((*this_).temp_db_head) );
        result |= data_database_head_reader_destroy( &((*this_).temp_db_head_reader) );
        result |= data_database_close( &((*this_).database) );
    }

    if ( (*this_).delete_db_when_finished )
    {
        U8_TRACE_INFO( "CASE: delete_db_when_finished == true" );
        u8dir_file_remove( utf8stringbuf_get_string( &((*this_).db_file_name) ) );  /* ignore possible errors */
    }

    (*this_).auto_writeback_to_json = false;
    (*this_).delete_db_when_finished = false;

    U8_TRACE_END_ERR( result );
    return result;
}

u8_error_t io_data_file_sync_to_disk ( io_data_file_t *this_ )
{
    U8_TRACE_BEGIN();
    u8_error_t result = U8_ERROR_NONE;

    /* update head data */
    if ( data_database_is_open( &((*this_).database) ) )
    {
        result = data_database_flush_caches( &((*this_).database) );

        if ( (*this_).auto_writeback_to_json )  /* ignore if already in_sync - if explicitly requested, simply do sync (again) */
        {
            result |= io_data_file_private_export( this_, utf8stringbuf_get_string( &((*this_).json_file_name) ) );
        }

        /* get sync revision */
        (*this_).sync_revision = data_database_get_revision( &((*this_).database) );
        U8_TRACE_INFO_INT( "sync_revision", (*this_).sync_revision );

        /* DATA_HEAD_KEY_DATA_FILE_LAST_SYNC_MOD_TIME */
        uint64_t mod_time;
        const char *const json_file_path = utf8stringbuf_get_string( &((*this_).json_file_name) );
        u8_error_t mtime_err = u8dir_file_get_modification_time( json_file_path, &mod_time );
        if ( mtime_err == U8_ERROR_NONE )
        {
            u8_u64_hex_t hex_time;
            u8_u64_get_hex( mod_time, &hex_time );
            result |= data_database_head_update_value_by_key( &((*this_).temp_db_head),
                                                              DATA_HEAD_KEY_FILE_LAST_SYNC_MOD_TIME,
                                                              &(hex_time[0]),
                                                              true,  /* create_if_not_found */
                                                              NULL
                                                            );
            U8_TRACE_INFO_STR( "io_data_file_sync_to_disk/DATA_FILE_LAST_SYNC_MOD_TIME", &(hex_time[0]) );
        }

        /* restore sync revision so that undo_redo history and this_ refer to the same revision */
        data_database_set_revision( &((*this_).database), (*this_).sync_revision );
    }

    U8_TRACE_END_ERR( result );
    return result;
}

bool io_data_file_is_externally_modified ( io_data_file_t *this_ )
{
    U8_TRACE_BEGIN();
    bool result = false;

    if ( data_database_is_open( &((*this_).database) ) )
    {
        {
            uint64_t mod_time;
            const char *const json_file_path = utf8stringbuf_get_string( &((*this_).json_file_name) );
            u8_error_t mtime_err = u8dir_file_get_modification_time( json_file_path, &mod_time );
            if ( mtime_err == U8_ERROR_NONE )
            {
                u8_u64_hex_t hex_time;
                u8_u64_get_hex( mod_time, &hex_time );

                data_head_t head_val;
                const u8_error_t db_err
                    = data_database_head_reader_get_head_by_key( &((*this_).temp_db_head_reader),
                                                                 DATA_HEAD_KEY_FILE_LAST_SYNC_MOD_TIME,
                                                                 &head_val
                                                               );
                if ( db_err == U8_ERROR_NONE )
                {
                    U8_TRACE_INFO_STR( "io_data_file_is_externally_modified/<actual measurement>        ", &(hex_time[0]) );
                    U8_TRACE_INFO_STR( "io_data_file_is_externally_modified/DATA_FILE_LAST_SYNC_MOD_TIME", data_head_get_value_const( &head_val ) );
                    if ( ! utf8string_equals_str( &(hex_time[0]), data_head_get_value_const( &head_val ) ) )
                    {
                        result = true;
                    }
                }
            }
        }
    }

    if ( result == true )
    {
        /* if the json file was modified, reset the sync revision to void: */
        const bool was_in_sync = io_data_file_is_in_sync( this_ );
        (*this_).sync_revision = DATA_REVISION_VOID;
        /* one may consider to set auto_writeback_to_json to false and indicate this to the user... */

        /* set the database revision so that an update notification gets send - if sync status changed: */
        if ( was_in_sync )
        {
            const data_revision_t revision = data_database_get_revision( &((*this_).database) );
            data_database_set_revision( &((*this_).database), revision );
            U8_TRACE_INFO_INT( "revision not in sync:", revision );
        }
    }

    U8_TRACE_END();
    return result;
}

u8_error_t io_data_file_trace_stats ( io_data_file_t *this_ )
{
    U8_TRACE_BEGIN();

    U8_TRACE_INFO_STR( "io_data_file_t:", utf8stringbuf_get_string( &((*this_).json_file_name) ) );

    const u8_error_t result = data_database_trace_stats( &((*this_).database) );

    U8_TRACE_END_ERR( result );
    return result;
}

u8_error_t io_data_file_private_guess_db_type ( const io_data_file_t *this_, const char *filename, bool *out_json )
{
    U8_TRACE_BEGIN();
    assert( filename != NULL );
    assert( out_json != NULL );
    u8_error_t scan_head_error = U8_ERROR_NONE;

    /* open file */
    universal_file_input_stream_t in_file;
    universal_file_input_stream_init( &in_file );
    scan_head_error |= universal_file_input_stream_open( &in_file, filename );

    /* import from stream */
    if ( scan_head_error == U8_ERROR_NONE )
    {
        char file_prefix[16];
        size_t prefix_size;
        assert( sizeof(file_prefix) == sizeof(DATA_DATABASE_SQLITE3_MAGIC) );
        scan_head_error = universal_file_input_stream_read( &in_file, &file_prefix, sizeof(file_prefix), &prefix_size );
        if (( scan_head_error == U8_ERROR_NONE )&&( prefix_size == sizeof(file_prefix) )
            &&( 0 == memcmp( &file_prefix, &DATA_DATABASE_SQLITE3_MAGIC, sizeof(file_prefix) ) ))
        {
            U8_TRACE_INFO_STR("File exists and starts with sqlite3 magic:", filename);
            *out_json = false;
        }
        else
        {
            U8_TRACE_INFO_STR("File exists and is not of type sqlite3:", filename);
            *out_json = true;
        }

        /* close file */
        scan_head_error |= universal_file_input_stream_close( &in_file );
    }
    else
    {
        U8_TRACE_INFO_STR("File does not exist", filename);
        *out_json = true;
    }

    /* cleanup */
    scan_head_error |= universal_file_input_stream_destroy( &in_file );

    U8_TRACE_END_ERR( scan_head_error );
    return scan_head_error;
}

u8_error_t io_data_file_private_import( io_data_file_t *this_,
                                        const char *src_file,
                                        data_stat_t *io_stat,
                                        u8_error_info_t *out_err_info )
{
    U8_TRACE_BEGIN();
    assert( src_file != NULL );
    assert( io_stat != NULL );
    assert( out_err_info != NULL );
    u8_error_info_init_void( out_err_info );
    u8_error_t import_err = U8_ERROR_NONE;
    universal_null_output_stream_t dev_null;
    universal_null_output_stream_init( &dev_null );
    utf8stream_writer_t out_null;
    utf8stream_writer_init( &out_null, universal_null_output_stream_get_output_stream( &dev_null ) );

    U8_TRACE_INFO_STR( "importing file:", src_file );
    if ( io_data_file_is_open( this_ ) )
    {
        static data_database_reader_t db_reader;
        data_database_reader_init( &db_reader, &((*this_).database) );
        static io_importer_t importer;
        io_importer_init( &importer, &db_reader, &((*this_).controller), &((*this_).temp_db_head) );
        {
            import_err = io_importer_import_file( &importer, IO_IMPORT_MODE_IMPORT, src_file, io_stat, out_err_info, &out_null );
            data_stat_trace( io_stat );
        }
        io_importer_destroy( &importer );
        data_database_reader_destroy( &db_reader );
    }
    else
    {
        import_err = U8_ERROR_NO_DB;
    }

    utf8stream_writer_destroy( &out_null );
    universal_null_output_stream_destroy( &dev_null );
    U8_TRACE_END_ERR( import_err );
    return import_err;
}

u8_error_t io_data_file_private_export( io_data_file_t *this_, const char *dst_file )
{
    U8_TRACE_BEGIN();
    assert( dst_file != NULL );
    u8_error_t export_err = U8_ERROR_NONE;

    U8_TRACE_INFO_STR( "exporting file:", dst_file );
    const char *document_filename = io_data_file_get_filename_const( this_ );
    if ( io_data_file_is_open( this_ ) )
    {
        static data_database_reader_t db_reader;
        data_database_reader_init( &db_reader, &((*this_).database) );
        static io_exporter_t exporter;
        io_exporter_init( &exporter, &db_reader );
        {
            data_stat_t export_stat;
            data_stat_init ( &export_stat );
            export_err = io_exporter_export_document_file( &exporter, IO_FILE_FORMAT_JSON, "title", document_filename, &export_stat );
            data_stat_trace( &export_stat );
            data_stat_destroy ( &export_stat );
        }
        io_exporter_destroy( &exporter );
        data_database_reader_destroy( &db_reader );
    }
    else
    {
        export_err = U8_ERROR_NO_DB;
    }

    U8_TRACE_END_ERR( export_err );
    return export_err;
}


/*
Copyright 2022-2026 Andreas Warnke

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.
*/
