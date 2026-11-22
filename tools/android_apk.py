"""Packs build/android/libmain.so and assets/ into bin/android/DokoCount.apk.

No Gradle: aapt2 links the manifest and the assets, the library is added to the zip, zipalign aligns it and apksigner
signs it with android/debug.keystore (made once with keytool, not in git).

    python tools/android_apk.py [--lib build/android/libmain.so]

ANDROID_HOME (default C:\\Android-Buildtools\\sdk) and JAVA_HOME (default Android Studio's jbr) say where the tools are.
"""

import argparse
import os
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

ROOT = Path( __file__ ).resolve().parent.parent


def newest( folder: Path, pattern: str ) -> Path:
    """The last entry of folder matching pattern in version order; stops when there is none."""
    found = sorted( folder.glob( pattern ), key=lambda p: [ int( x ) if x.isdigit() else x for x in p.name.replace( "-", "." ).split( "." ) ] )
    if not found:
        sys.exit( f"nothing like {pattern} in {folder}" )
    return found[ -1 ]


def run( args: list ) -> None:
    """Runs a tool and stops when it fails."""
    print( " ".join( str( a ) for a in args ) )
    result = subprocess.run( [ str( a ) for a in args ] )
    if result.returncode != 0:
        sys.exit( f"failed ({result.returncode}): {args[ 0 ]}" )


def main() -> None:
    parser = argparse.ArgumentParser( description=__doc__.splitlines()[ 0 ] )
    parser.add_argument( "--lib", default=str( ROOT / "build" / "android" / "libmain.so" ) )
    parser.add_argument( "--out", default=str( ROOT / "bin" / "android" / "DokoCount.apk" ) )
    options = parser.parse_args()

    sdk = Path( os.environ.get( "ANDROID_HOME", r"C:\Android-Buildtools\sdk" ) )
    java = Path( os.environ.get( "JAVA_HOME", r"C:\Program Files\Android\Android Studio\jbr" ) )
    os.environ[ "JAVA_HOME" ] = str( java )
    os.environ[ "PATH" ] = str( java / "bin" ) + os.pathsep + os.environ[ "PATH" ]
    tools = newest( sdk / "build-tools", "*" )
    platform = newest( sdk / "platforms", "android-*" ) / "android.jar"

    lib = Path( options.lib )
    if not lib.is_file():
        sys.exit( f"no library: {lib} (build the preset android first)" )

    work = ROOT / "work" / "apk"
    if work.exists():
        shutil.rmtree( work )
    work.mkdir( parents=True )
    linked = work / "linked.apk"
    unaligned = work / "unaligned.apk"
    aligned = work / "aligned.apk"

    # The icon (android/res, drawn by tools/make_icon.py) is compiled first.
    resources = work / "res.zip"
    run( [ tools / "aapt2.exe", "compile", "--dir", ROOT / "android" / "res", "-o", resources ] )
    run( [ tools / "aapt2.exe", "link", "-o", linked, "--manifest", ROOT / "android" / "AndroidManifest.xml", "-I",
           platform, "-A", ROOT / "assets", resources ] )

    with zipfile.ZipFile( linked ) as source, zipfile.ZipFile( unaligned, "w" ) as target:
        for item in source.infolist():
            target.writestr( item, source.read( item.filename ) )
        target.write( lib, "lib/arm64-v8a/libmain.so", compress_type=zipfile.ZIP_DEFLATED )

    run( [ tools / "zipalign.exe", "-f", "-p", "4", unaligned, aligned ] )

    keystore = ROOT / "android" / "debug.keystore"
    if not keystore.is_file():
        run( [ java / "bin" / "keytool.exe", "-genkeypair", "-keystore", keystore, "-storepass", "android", "-keypass",
               "android", "-alias", "debug", "-keyalg", "RSA", "-keysize", "2048", "-validity", "10000", "-dname",
               "CN=DokoCount Debug" ] )

    out = Path( options.out )
    out.parent.mkdir( parents=True, exist_ok=True )
    run( [ tools / "apksigner.bat", "sign", "--ks", keystore, "--ks-pass", "pass:android", "--ks-key-alias", "debug",
           "--out", out, aligned ] )
    print( f"apk: {out} ({out.stat().st_size // 1024} KB)" )


if __name__ == "__main__":
    main()
