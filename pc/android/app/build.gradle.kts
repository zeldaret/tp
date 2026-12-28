plugins {
    id("com.android.application")
    kotlin("android")
}

val cxxDir = file(".cxx")
val markerFile = file(".cxx/.cleaned_mcpu_fix16")
if (cxxDir.exists() && !markerFile.exists()) {
    cxxDir.listFiles()?.forEach { child ->
        child.deleteRecursively()
    }
    cxxDir.mkdirs()
    markerFile.createNewFile()
}

android {
    namespace = "org.linifadomra.couragereborn"
    compileSdk = 35
    ndkVersion = "30.0.15729638"

    defaultConfig {
        applicationId = "org.linifadomra.couragereborn"
        minSdk = 28
        targetSdk = 35
        versionCode = 1
        versionName = "0.9.1"

        ndk {
            abiFilters += "arm64-v8a"
        }

        externalNativeBuild {
            cmake {
                targets += "courage"
                val cmakeArgs = mutableListOf(
                    "-DANDROID_STL=c++_shared",
                    "-DCPM_SOURCE_CACHE=${project.rootDir}/.cpm-cache",
                    "-DCMAKE_LIBRARY_PATH=",
                    "-DCMAKE_SYSTEM_IGNORE_PATH=/usr/lib/x86_64-linux-gnu;/usr/include/x86_64-linux-gnu",
                    "-DRAINFALL_USE_GLES3=ON"
                )
                val defaultJobs = maxOf(1, Runtime.getRuntime().availableProcessors() / 2)
                val jobs = (project.findProperty("CR_NATIVE_JOBS") as String?)?.toIntOrNull()
                    ?: defaultJobs
                val linkJobs = maxOf(1, jobs / 4)
                cmakeArgs += "-DCMAKE_JOB_POOLS=compile=$jobs;link=$linkJobs"
                cmakeArgs += "-DCMAKE_JOB_POOL_COMPILE=compile"
                cmakeArgs += "-DCMAKE_JOB_POOL_LINK=link"
                val hostShadercross = project.findProperty("CR_HOST_SHADERCROSS") as String?
                if (!hostShadercross.isNullOrBlank()) {
                    cmakeArgs += "-DCR_HOST_SHADERCROSS=$hostShadercross"
                }
                arguments += cmakeArgs
            }
        }
    }

    externalNativeBuild {
        cmake {
            path = file("../../CMakeLists.txt")
            version = "3.30.5"
        }
    }

    sourceSets {
        getByName("main") {
            assets.srcDirs("src/main/assets", "build/generated-assets")
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    buildTypes {
        release {
            isMinifyEnabled = false
            signingConfig = signingConfigs.getByName("debug")
            externalNativeBuild.cmake.arguments += "-DCMAKE_BUILD_TYPE=Release"
        }
        debug {
            isMinifyEnabled = false
            externalNativeBuild.cmake.arguments += "-DCMAKE_BUILD_TYPE=RelWithDebInfo"
        }
    }
}

tasks.withType<org.jetbrains.kotlin.gradle.tasks.KotlinCompile>().configureEach {
    compilerOptions {
        jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17)
    }
}


androidComponents.onVariants { variant ->
    val variantName = variant.name.replaceFirstChar { it.uppercase() }
    afterEvaluate {
        tasks.findByName("merge${variantName}Assets")
            ?.dependsOn("externalNativeBuild$variantName")
    }
}
