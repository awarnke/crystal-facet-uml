//! This module implements a TestFixture (test environment) for testing the
//! gui of crystal-facet-uml.

use atspi::{
    AccessibilityConnection,
    proxy::accessible::{AccessibleProxy, ObjectRefExt},
    proxy::action::ActionProxy,
};
//use futures::executor::block_on;
use std::collections::VecDeque;
use std::error::Error;
use std::path::Path;
//use std::future::Future;
//use futures::Future;
//use zbus::Connection;
use zbus::proxy::CacheProperties;

const PROXY_DESTINATION: &str = "org.a11y.atspi.Registry";
const PROXY_PATH: &str = "/org/a11y/atspi/accessible/root";
const PROXY_INTERFACE: &str = "org.a11y.atspi.Accessible";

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
async fn find_widget_by_name<'a>(
    conn: &'a zbus::Connection,
    root: &mut AccessibleProxy<'a>,
    target_name: &str,
) -> Result<Option<AccessibleProxy<'a>>, Box<dyn Error>> {
    let mut queue = VecDeque::from([root.clone()]);

    while let Some(node) = queue.pop_front() {
        print!(
            "Found widget with name {}\n",
            node.name().await.unwrap_or_default()
        );

        if node.name().await.unwrap_or_default() == target_name {
            return Ok(Some(node));
        }

        for child_ref in node.get_children().await? {
            let child = child_ref.into_accessible_proxy(&conn).await?;
            queue.push_back(child);
        }
    }

    Ok(None)
}

/// Finds and connects to an app, calls sequence on it
///
/// # Arguments
///
/// * `sequence` - A function that runs a command sequence on the application proxy
///
pub async fn find_app_by_name<'a>(
    app_name: &str,
    conn: &'a mut Option<AccessibilityConnection>,
    app_proxy: &mut Option<AccessibleProxy<'a>>,
) -> Result<&'a Option<AccessibilityConnection>, ()> {
    // Connect to the accessibility interface
    print!("Connecting to the a11y interface...\n");


    print!("Getting root proxy\n");
    *conn = Some(AccessibilityConnection::new().await.unwrap());
    let search_app: Option<AccessibleProxy<'_>>;
    match conn
    {
        None => { search_app = None }
        Some(a_conn) => {
            search_app = Some(AccessibleProxy::builder(a_conn.connection())
            .destination(PROXY_DESTINATION)
            .unwrap()
            .path(PROXY_PATH)
            .unwrap()
            .interface(PROXY_INTERFACE)
            .unwrap()
            .cache_properties(CacheProperties::No)
            .build()
            .await
            .unwrap());
        }
    }

    let fix_conn = conn;
    match (fix_conn,search_app) {
        (None,_) => { print!("error\n"); },
        (_,None) => { print!("error\n"); },
        (Some(a_conn),Some(proxy)) => {
            // Find application
            print!("Finding application. Searching for: {app_name:?}\n");
            let mut found_app: Option<AccessibleProxy<'_>> = None;
            for child in proxy.get_children().await.unwrap() {
                //let c_conn = proxy.inner().connection();
                let app = child.into_accessible_proxy(a_conn.connection()).await.unwrap();
                if app.get_role().await.unwrap() == atspi::Role::Application {
                    let name = app.name().await.unwrap();
                    print!("Found app with name {}\n", name);
                    if name == app_name {
                        print!("Name matches\n");
                        found_app = Some(app);
                    }
                }
            }
            *app_proxy = found_app.clone();
        }
    }

    if app_proxy.is_some()
    {
         Ok(conn)
    }
    else
    {
        Err(())
    }
}

/// Finds and connects to an app, calls sequence on it
///
/// # Arguments
///
/// * `sequence` - A function that runs a command sequence on the application proxy
///
pub async fn trigger_button<'par_activity>(
    widget_name: &str,
    conn: &'par_activity Option<AccessibilityConnection>,
    app: &mut Option<AccessibleProxy<'par_activity>>,
) -> Result<(), ()> {
    // Connect to the accessibility interface
    print!("triggering button...\n");

    // Recursively find and click the target widget
    match (conn,app) {
        (None,_) => { print!("error\n"); },
        (_,None) => { print!("error\n"); },
        (Some(a_conn),Some(proxy)) => {
            //let conn = app.inner().connection();
            if let Some(button) = find_widget_by_name(&a_conn.connection(), proxy, widget_name).await.unwrap() {
                let action = ActionProxy::builder(&a_conn.connection())
                .destination(button.inner().destination().clone())
                .unwrap()
                .path(button.inner().path().clone())
                .unwrap()
                .build()
                .await
                .unwrap();

                // Action 0 is typically "click" or "activate", which emits the GSignal
                action.do_action(0).await.unwrap();
                println!("Triggered GSignal via AT-SPI!");
            }
        }
    }

    return Ok(());
}


/// A test fixture allows to access the test environment;
/// it consists of paths to the executable under test and to a directory to
/// store temporary data
///
/// # Lifetimes
///
/// * `'my_life` refers to the lifetime of a `TestFixture`: This is set up
///   for the duration of executing one test case.
///
#[derive(Debug, Copy, Clone, PartialEq)]
pub struct FixtureGui<'my_life> {
    pub(super) exe_to_test: &'my_life str,
    pub(super) temp_dir: &'my_life str,
    pub(super) app_name_to_test: &'my_life str,
}

/// The `FixtureGui` test fixture comes with a constructor
impl<'arg_a, 'arg_b, 'my_life> FixtureGui<'my_life> {
    /// Defines a test fixture (the test environment) for gui tests
    ///
    /// # Arguments
    ///
    /// * `exe_to_test` - A path to the executable to be tested
    /// * `temp_dir` - A path to a directory that exists and can be used for testing
    ///
    pub fn new(exe_to_test: &'arg_a str, temp_dir: &'arg_b str) -> FixtureGui<'my_life>
    where
        'arg_a: 'my_life,
        'arg_b: 'my_life,
    {
        let app_name: &str = Path::new(exe_to_test)
            .file_name()
            .unwrap()
            .to_str()
            .unwrap();
        FixtureGui {
            exe_to_test: exe_to_test,
            temp_dir: temp_dir,
            app_name_to_test: app_name,
        }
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
