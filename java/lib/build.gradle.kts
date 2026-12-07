plugins {
    `java-library`
    `maven-publish`
}

// Reverse-DNS: Maven Central rejects a bare group like "morfo".
group = "io.github.fernandozuher"
version = "0.1.0"

java {
    withSourcesJar()
    withJavadocJar()
}

// --release rather than a toolchain: 25 is the floor the jar promises, and a
// toolchain would also demand that exact JDK be installed, which fails the
// build on a machine that has only a newer one. Any JDK from 25 up compiles
// this to Java 25 class files against the Java 25 API.
tasks.withType<JavaCompile>().configureEach {
    options.release.set(25)
}

// No --enable-preview here, deliberately. A class file compiled with preview
// features on carries a minor-version marker that makes the JVM refuse to load
// it on anything but the exact JDK that produced it, which would make a
// published jar unusable. Nothing in lib/ needs a preview feature.

repositories {
    mavenCentral()
}

// JUnit is test-scoped: it stays out of the jar and out of the published POM.
dependencies {
    testImplementation(platform("org.junit:junit-bom:5.14.0"))
    testImplementation("org.junit.jupiter:junit-jupiter")
    testRuntimeOnly("org.junit.platform:junit-platform-launcher")
}

tasks.test {
    useJUnitPlatform()
    testLogging {
        events("failed")
        exceptionFormat = org.gradle.api.tasks.testing.logging.TestExceptionFormat.FULL
    }
}

publishing {
    publications {
        create<MavenPublication>("maven") {
            artifactId = "morfo"
            from(components["java"])

            pom {
                name.set("morfo")
                description.set(
                    "Ergonomic competitive-programming input reading, plus the " +
                        "collections/math/nullish helpers the JDK leaves out."
                )
                url.set("https://github.com/fernandozuher/morfo")

                licenses {
                    license {
                        name.set("MIT License")
                        url.set("https://github.com/fernandozuher/morfo/blob/main/LICENSE")
                    }
                }
                developers {
                    developer {
                        id.set("fernandozuher")
                        name.set("Fernando Cavalcante")
                    }
                }
                scm {
                    url.set("https://github.com/fernandozuher/morfo")
                    connection.set("scm:git:https://github.com/fernandozuher/morfo.git")
                    developerConnection.set("scm:git:ssh://git@github.com/fernandozuher/morfo.git")
                }
            }
        }
    }
}

// Javadoc warnings fail the build, the way -warnaserror already makes a
// missing XML doc comment fail the C# port. Without this javadoc reported
// 313 missing @param/@return tags and exited 0, so CI stayed green while
// the published API documented none of its parameters.
//
// Xmaxwarns is raised alongside it because javadoc stops listing after 100
// by default and says nothing about the rest — which is what hid the true
// count: the first pass looked like 100 warnings in 9 files and was
// actually 313 in 16. On a failure the whole list should be readable.
tasks.withType<Javadoc>().configureEach {
    (options as StandardJavadocDocletOptions).apply {
        addBooleanOption("Xwerror", true)
        addStringOption("Xmaxwarns", "100000")
    }
}
