plugins {
    application
}

tasks.withType<JavaCompile>().configureEach {
    options.release.set(25)
}

repositories {
    mavenCentral()
}

dependencies {
    implementation(project(":lib"))
}

application {
    mainClass.set("Basic")
}

tasks.named<JavaExec>("run") {
    standardInput = System.`in`
}
