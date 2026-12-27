# MyOS Mobile

A futuristic Android-based hybrid experience built as a dedicated app layer. This project lives beside the existing MyOS desktop/kernel work and does not replace or modify it.

## Architecture
- Android app written in Kotlin.
- Jetpack Compose UI with a custom futuristic visual system.
- HOME/launcher entry point (the user can choose it as the default home app).
- Android remains responsible for the kernel, drivers, radio, security model, and privileged system services.
- Future modules: Control Center (supported APIs only), Settings hub, Files, AI assistant, update client, and app catalog.

## Build
Open the `mobile/` directory in Android Studio with Android SDK 35 installed, then sync Gradle and run the `app` configuration.

## Current status
Phase 1 foundation: Gradle project, launcher activity, and first Compose home screen. This is an app/launcher layer, not a replacement Android ROM or privileged system UI.
