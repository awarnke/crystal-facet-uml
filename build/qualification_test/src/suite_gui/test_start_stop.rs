use super::fixture::FixtureGui;
use super::fixture_dbus::FixtureGuiDbus;
use std::any::Any;
use std::path::PathBuf;
use std::process::Command;
use std::thread;
use std::time::Duration;

/// Traverse the object tree without relying on child indexes,
/// trigger the first widget with name "Close"
///
/// # Arguments
///
/// * `app_name` - The name of the application
///
/// # Errors
///
/// This function returns `Err()` if the test case produced an unexpected result
///
/// # Panics
///
/// This function panics if the test environment or the test causes errors.
///
fn trigger_close_button(app_name: String) -> Result<(), ()> {
    thread::sleep(Duration::from_millis(1000));
    let result: Result<(), ()> = trpl::block_on(async {
        let applist: FixtureGuiDbus = FixtureGuiDbus::new().await;
        let app: FixtureGuiDbus = applist.select_app_by_name(app_name.as_str()).await.unwrap();
        app.trigger_button("Close").await
    });
    result
}

/// Test that starting and stopping the gui mode is possible.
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
    let thread_handle = thread::spawn(|| trigger_close_button(app_name));

    print!("call: {} -u {}\n", environment.exe_to_test, db_to_use_param);
    let output1 = Command::new(environment.exe_to_test)
        .args(&["-u", &db_to_use_param])
        .output()
        .expect("Err at running process");

    // While starting a process and using its input and output streams can be done
    // syhchronously, sending and receiving messages via dbus is asynchronous:
    let join_result: Result<Result<(), ()>, Box<dyn Any + Send + 'static>> = thread_handle.join();
    let thread_result: Result<(), ()> = if let Ok(has_result) = join_result {
        has_result
    } else {
        Err(())
    };

    let stdout1 = match std::string::String::from_utf8(output1.stdout) {
        Ok(stdout) => stdout,
        Err(_err) => return Result::Err(()),
    };

    /* check that the exit code is 0 */
    let exit_ok1: bool = output1.status.success();

    print!("testcase_start_stop: <<{}>>:{}\n", stdout1, stdout1.len());
    if exit_ok1 && thread_result.is_ok() {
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
