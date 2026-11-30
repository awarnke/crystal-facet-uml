//! This module implements a TestFixture (test environment) for testing the
//! gui of crystal-facet-uml.

use atspi::{
    AccessibilityConnection,
    proxy::accessible::{AccessibleProxy, ObjectRefExt},
    proxy::action::ActionProxy,
};
use std::collections::VecDeque;
use std::error::Error;
use zbus::{
    proxy::CacheProperties,
    Connection,
};

const PROXY_DESTINATION: &str = "org.a11y.atspi.Registry";
const PROXY_PATH: &str = "/org/a11y/atspi/accessible/root";
const PROXY_INTERFACE: &str = "org.a11y.atspi.Accessible";

/// A test fixture allows the test environment to access the object-under-test.
///
/// # Lifetimes
///
/// * `'my_life` refers to the lifetime of a `TestFixture`: This is set up
///   for the duration of executing one test case.
///
#[derive(Debug, Clone)]
pub struct FixtureGuiDbus<'my_life> {
    pub(super) conn: Connection,
    pub(super) root: AccessibleProxy<'my_life>,
}

/// The `FixtureGuiDbus` test fixture comes with a constructor
impl<'my_life> FixtureGuiDbus<'my_life> {
    /// Defines a test fixture (the test environment) for gui tests
    ///
    /// # Arguments
    ///
    pub fn new() -> FixtureGuiDbus<'my_life>
    {
        // Connect to the accessibility interface
        print!("Connecting to the a11y interface...\n");

        let result = trpl::block_on(async {
            print!("Getting root proxy\n");
            let new_conn = AccessibilityConnection::new().await.unwrap();
            let new_root = AccessibleProxy::builder(new_conn.connection())
            .destination(PROXY_DESTINATION)
            .unwrap()
            .path(PROXY_PATH)
            .unwrap()
            .interface(PROXY_INTERFACE)
            .unwrap()
            .cache_properties(CacheProperties::No)
            .build()
            .await
            .unwrap();
            FixtureGuiDbus{conn:new_conn.connection().clone(),root:new_root}
        });

        result
    }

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
    /*
    async fn find_widget_by_name<'a>(
        self,
        target_name: &str,
    ) -> Result<Option<AccessibleProxy<'a>>, Box<dyn Error>>
    where
    'my_life : 'a,
    {
        let mut queue = VecDeque::from([self.root]);

        while let Some(node) = queue.pop_front() {
            print!(
                "Found widget with name {}\n",
                node.name().await.unwrap_or_default()
            );

            if node.name().await.unwrap_or_default() == target_name {
                return Ok(Some(node));
            }

            for child_ref in node.get_children().await? {
                let child = child_ref.into_accessible_proxy(&self.conn).await?;
                queue.push_back(child);
            }
        }

        Ok(None)
    }
    */

    /// Finds and connects to an app, calls sequence on it
    ///
    /// # Arguments
    ///
    /// * `sequence` - A function that runs a command sequence on the application proxy
    ///
    pub async fn find_app_by_name<'a>(
        mut self,
        app_name: &str,
    ) -> Result<FixtureGuiDbus<'a>, ()> {
        let self_clone = self.root.clone();

        // Find application
        print!("Finding application. Searching for: {app_name:?}\n");
        let mut found_app: Option<AccessibleProxy<'_>> = None;
        for child in self_clone.get_children().await.unwrap() {
            let c_conn = self_clone.inner().connection();
            let app = child.into_accessible_proxy(c_conn).await.unwrap();
            if app.get_role().await.unwrap() == atspi::Role::Application {
                let name = app.name().await.unwrap();
                print!("Found app with name {}\n", name);
                if name == app_name {
                    print!("Name matches\n");
                    found_app = Some(app.clone());
                }
            }
        }

        if let Some(new_root) = found_app
        {
            self.root = new_root;
            Ok(FixtureGuiDbus{conn:self.conn,root:new_root})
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
        mut self,
        widget_name: &str,
    ) -> Result<(), ()> {
        // Connect to the accessibility interface
        print!("triggering button...\n");

        // Recursively find and click the target widget
        //let conn = app.inner().connection();
        if let Some(button) = find_widget_by_name(&self.conn, &mut self.root, widget_name).await.unwrap()
        {
            let action = ActionProxy::builder(&self.conn)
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
        return Ok(());
    }
}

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
