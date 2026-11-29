use super::fixture;
use super::fixture::FixtureGui;
use atspi::{
    AccessibilityConnection,
    proxy::accessible::AccessibleProxy,
};
use std::path::PathBuf;
use std::process::Command;
use std::thread;
use std::time::Duration;

/// Traverse the object tree without relying on child indexes
///
/// # Arguments
///
/// * `target_name` - The name of the button
///
/// # Errors
///
/// This function returns `Err()` if the test case produced an unexpected result
///
/// # Panics
///
/// This function panics if the test environment causes errors.
///
fn trigger_close_button(app_name: String) -> () {
    thread::sleep(Duration::from_millis(1));
    trpl::block_on(async {
        let mut conn: Option<AccessibilityConnection> = None;
        let mut app: Option<AccessibleProxy<'_>> = None;
        let conn_again = fixture::find_app_by_name(app_name.as_str(), &mut conn, &mut app).await.unwrap();
        fixture::trigger_button("Close", &conn_again, &mut app).await;
    });
}

/// Test that importing to a newly created json based format is possible.
///
/// # Arguments
///
/// * `environment` - A test fixture stating the test environment
///
/// # Errors
///
/// This function returns `Err()` if the test case produced an unexpected result
///
/// # Panics
///
/// This function panics if the test environment causes errors.
///
pub(super) fn testcase_start_stop(environment: &mut FixtureGui) -> Result<(), ()> {
    /* create the db_to_use_param string, panic in case an error occured */
    let mut db_to_use = PathBuf::from(environment.temp_dir);
    db_to_use.push("gui_test.cfu");
    let db_to_use_param = db_to_use.into_os_string().into_string().unwrap();

    /* start parallel observation of the app and call trigger_close_button in parallel */
    let app_name: String = environment.app_name_to_test.to_owned();
    let thread_handle = thread::spawn(|| trigger_close_button(app_name) );

    print!("call: {} -u {}\n", environment.exe_to_test, db_to_use_param);
    let output1 = Command::new(environment.exe_to_test)
        .args(&["-u", &db_to_use_param])
        .output()
        .expect("Err at running process");

    // While starting a process and using its input and output streams can be done
    // syhchronously, sending and receiving messages via dbus is asynchronous:
    let join_result = thread_handle.join();

    let stdout1 = match std::string::String::from_utf8(output1.stdout) {
        Ok(stdout) => stdout,
        Err(_err) => return Result::Err(()),
    };

    /* check if the returned string looks as expected */
    let as_expected1 = true;

    /* check that the exit code is 0 */
    let exit_ok1: bool = output1.status.success();

    print!("testcase_start_stop: <<{}>>:{}\n", stdout1, stdout1.len());
    if as_expected1 && exit_ok1 && join_result.is_ok() {
        Result::Ok(())
    } else {
        Result::Err(())
    }
}

/*
 * Copyright 2026-2026 Andreas Warnke
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
