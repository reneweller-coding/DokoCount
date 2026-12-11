"""Packs the built program into dist/: a Windows zip (program, assets, manual as PDF, credits) and the APK.

    python tools/package.py

Build first: .\build.ps1 msvc and .\build.ps1 android. The version is read from CMakeLists.txt.
"""

import re
import shutil
import sys
import zipfile
from pathlib import Path

ROOT = Path( __file__ ).resolve().parent.parent


def main() -> None:
    version = re.search( r"project\( DokoCount VERSION ([0-9.]+)", ( ROOT / "CMakeLists.txt" ).read_text( encoding="utf-8" ) )
    if not version:
        sys.exit( "no version in CMakeLists.txt" )
    version = version.group( 1 )
    dist = ROOT / "dist"
    dist.mkdir( exist_ok=True )
    manual = ROOT / "docs" / "manual" / "DokoCount-Handbuch.pdf"  # py -3 tools/manual/make_manual.py; not in the APK
    if not manual.is_file():
        print( f"no manual at {manual}: python tools/manual/make_manual.py first" )

    exe = ROOT / "bin" / "msvc" / "DokoCount.exe"
    if not exe.is_file():
        sys.exit( f"not built: {exe}" )
    target = dist / f"DokoCount-{version}-windows.zip"
    with zipfile.ZipFile( target, "w", zipfile.ZIP_DEFLATED ) as z:
        z.write( exe, "DokoCount/DokoCount.exe" )
        for f in sorted( ( ROOT / "assets" ).rglob( "*" ) ):
            if f.is_file():
                z.write( f, "DokoCount/assets/" + f.relative_to( ROOT / "assets" ).as_posix() )
        z.write( ROOT / "docs" / "HANDBUCH.md", "DokoCount/Handbuch.md" )
        if manual.is_file():
            z.write( manual, "DokoCount/DokoCount-Handbuch.pdf" )
        z.write( ROOT / "docs" / "CREDITS.txt", "DokoCount/CREDITS.txt" )
    print( f"{target} ({target.stat().st_size // 1024} KB)" )

    linux = ROOT / "bin" / "linux" / "DokoCount"
    if linux.is_file():
        import tarfile
        out = dist / f"DokoCount-{version}-linux.tar.gz"
        with tarfile.open( out, "w:gz" ) as t:
            info = t.gettarinfo( str( linux ), "DokoCount/DokoCount" )
            info.mode = 0o755
            with open( linux, "rb" ) as f:
                t.addfile( info, f )
            for f in sorted( ( ROOT / "assets" ).rglob( "*" ) ):
                if f.is_file():
                    t.add( f, "DokoCount/assets/" + f.relative_to( ROOT / "assets" ).as_posix() )
            t.add( ROOT / "docs" / "HANDBUCH.md", "DokoCount/Handbuch.md" )
            if manual.is_file():
                t.add( manual, "DokoCount/DokoCount-Handbuch.pdf" )
            t.add( ROOT / "docs" / "CREDITS.txt", "DokoCount/CREDITS.txt" )
        print( f"{out} ({out.stat().st_size // 1024} KB)" )
    else:
        print( f"no Linux build at {linux}: wsl sh tools/build_linux.sh first" )

    apk = ROOT / "bin" / "android" / "DokoCount.apk"
    if apk.is_file():
        out = dist / f"DokoCount-{version}.apk"
        shutil.copyfile( apk, out )
        print( f"{out} ({out.stat().st_size // 1024} KB)" )
    else:
        print( f"no APK at {apk}: .\build.ps1 android first" )


if __name__ == "__main__":
    main()
