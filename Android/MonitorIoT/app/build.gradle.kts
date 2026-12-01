plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}

android {
    namespace = "cl.inacap.monitoriot"
    compileSdk = 37

    defaultConfig {
        applicationId = "cl.inacap.monitoriot"
        minSdk = 26
        targetSdk = 37
        versionCode = 1
        versionName = "1.0"
    }
}
