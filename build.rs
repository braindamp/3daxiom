use std::env;
use std::path::PathBuf;
use std::process::Command;

fn run(command: &mut Command) {
    let status = command
        .status()
        .unwrap_or_else(|error| panic!("could not run {command:?} ({error})"));
    assert!(status.success(), "{command:?} exited with {status}");
}

fn main() {
    for path in ["include/axiom.h", "native/vector.h", "native/state.h", "native/projection.h", "native/axiom.c", "native/projection.c"] {
        println!("cargo:rerun-if-changed={path}");
    }
    for tool in ["CC", "AR"] {
        println!("cargo:rerun-if-env-changed={tool}");
    }
    assert!(
        cfg!(unix) && env::var_os("HOST") == env::var_os("TARGET"),
        "the bundled C build currently supports native Unix targets"
    );

    let out = PathBuf::from(env::var_os("OUT_DIR").unwrap());
    let archive = out.join("libthreedaxiom_native.a");
    let cc = env::var_os("CC").unwrap_or_else(|| "cc".into());
    let ar = env::var_os("AR").unwrap_or_else(|| "ar".into());
    let opt = env::var("OPT_LEVEL").unwrap();
    let opt = if opt == "z" { "s" } else { &opt };

    let mut objects = Vec::new();
    for unit in ["axiom", "projection"] {
        let object = out.join(format!("{unit}.o"));
        run(Command::new(&cc)
            .args(["-std=c11", "-Iinclude", "-fPIC", "-ffp-contract=off"])
            .arg(format!("-O{opt}"))
            .args(["-c", &format!("native/{unit}.c"), "-o"])
            .arg(&object));
        objects.push(object);
    }
    run(Command::new(ar).arg("crs").arg(&archive).args(objects));

    println!("cargo:rustc-link-search=native={}", out.display());
    println!("cargo:rustc-link-lib=static=threedaxiom_native");
    println!("cargo:rustc-link-lib=m");
}
