plugins {
    id("com.android.application")
    id("kotlin-android")
    // The Flutter Gradle Plugin must be applied after the Android and Kotlin Gradle plugins.
    id("dev.flutter.flutter-gradle-plugin")
}

android {
    namespace = "com.monithor.app"
    compileSdk = flutter.compileSdkVersion
    ndkVersion = flutter.ndkVersion

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = JavaVersion.VERSION_17.toString()
    }

    defaultConfig {
        applicationId = "com.monithor.app"
        minSdk = flutter.minSdkVersion
        targetSdk = flutter.targetSdkVersion
        versionCode = flutter.versionCode
        versionName = flutter.versionName
    }

    signingConfigs {
        create("release") {
            val keystorePath = System.getenv("MONITHOR_KEYSTORE_PATH")
            val keystorePass = System.getenv("MONITHOR_KEYSTORE_PASS") ?: ""
            val keyPass = System.getenv("MONITHOR_KEY_PASS") ?: ""
            if (keystorePath != null) {
                storeFile = file(keystorePath)
                storePassword = keystorePass
                keyAlias = "monithor"
                keyPassword = keyPass
            }
        }
    }

    buildTypes {
        release {
            val hasKeystore = System.getenv("MONITHOR_KEYSTORE_PATH") != null
            signingConfig = if (hasKeystore)
                signingConfigs.getByName("release")
            else
                signingConfigs.getByName("debug")
            isMinifyEnabled = true
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
        }
    }
}

flutter {
    source = "../.."
}
