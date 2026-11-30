#!/usr/bin/env python3
"""Package editors/vscode into an installable VS Code .vsix archive (zero external deps)."""

from __future__ import annotations

import argparse
import json
import sys
import xml.etree.ElementTree as ET
import xml.sax.saxutils as saxutils
import zipfile
from pathlib import Path


EXT_DIR = Path(__file__).resolve().parent.parent

INCLUDED_FILES = [
    "package.json",
    "README.md",
    "LICENSE",
    "icon.png",
    "language-configuration.json",
    "syntaxes/ran.tmLanguage.json",
    "snippets/ran.code-snippets",
    "themes/ran-sea-color-theme.json",
]

CONTENT_TYPES_XML = """<?xml version="1.0" encoding="utf-8"?>
<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types">
  <Default Extension=".json" ContentType="application/json"/>
  <Default Extension=".code-snippets" ContentType="application/json"/>
  <Default Extension=".md" ContentType="text/markdown"/>
  <Default Extension=".png" ContentType="image/png"/>
  <Default Extension=".vsixmanifest" ContentType="text/xml"/>
  <Override PartName="/extension/LICENSE" ContentType="text/plain"/>
</Types>
"""


def build_manifest_xml(pkg: dict) -> str:
    publisher = saxutils.escape(str(pkg["publisher"]))
    name = saxutils.escape(str(pkg["name"]))
    version = saxutils.escape(str(pkg["version"]))
    display_name = saxutils.escape(str(pkg["displayName"]))
    description = saxutils.escape(str(pkg["description"]))
    categories = saxutils.escape(",".join(pkg.get("categories", [])))
    tags = saxutils.escape(",".join(pkg.get("keywords", [])))
    repo_url = saxutils.escape(str(pkg.get("repository", {}).get("url", "")))
    vscode_engine = saxutils.escape(str(pkg["engines"]["vscode"]))
    icon = saxutils.escape(str(pkg["icon"]))

    return f"""<?xml version="1.0" encoding="utf-8"?>
<PackageManifest Version="2.0.0" xmlns="http://schemas.microsoft.com/developer/vsx-schema/2011" xmlns:d="http://schemas.microsoft.com/developer/vsx-schema-design/2011">
  <Metadata>
    <Identity Language="en-US" Id="{name}" Version="{version}" Publisher="{publisher}"/>
    <DisplayName>{display_name}</DisplayName>
    <Description xml:space="preserve">{description}</Description>
    <Tags>{tags}</Tags>
    <Categories>{categories}</Categories>
    <GalleryFlags>Public</GalleryFlags>
    <Properties>
      <Property Id="Microsoft.VisualStudio.Code.Engine" Value="{vscode_engine}"/>
      <Property Id="Microsoft.VisualStudio.Code.ExtensionDependencies" Value=""/>
      <Property Id="Microsoft.VisualStudio.Code.ExtensionPack" Value=""/>
      <Property Id="Microsoft.VisualStudio.Code.ExtensionKind" Value="ui,workspace"/>
      <Property Id="Microsoft.VisualStudio.Services.Links.Source" Value="{repo_url}"/>
      <Property Id="Microsoft.VisualStudio.Services.Links.GitHub" Value="{repo_url}"/>
    </Properties>
    <License>extension/LICENSE</License>
    <Icon>extension/{icon}</Icon>
  </Metadata>
  <Installation>
    <InstallationTarget Id="Microsoft.VisualStudio.Code"/>
  </Installation>
  <Dependencies/>
  <Assets>
    <Asset Type="Microsoft.VisualStudio.Code.Manifest" Path="extension/package.json" Addressable="true"/>
    <Asset Type="Microsoft.VisualStudio.Services.Content.Details" Path="extension/README.md" Addressable="true"/>
    <Asset Type="Microsoft.VisualStudio.Services.Content.License" Path="extension/LICENSE" Addressable="true"/>
    <Asset Type="Microsoft.VisualStudio.Services.Icons.Default" Path="extension/{icon}" Addressable="true"/>
  </Assets>
</PackageManifest>
"""


def package_vsix(output_path: Path) -> Path:
    pkg = json.loads((EXT_DIR / "package.json").read_text(encoding="utf-8"))
    for rel in INCLUDED_FILES:
        file_path = EXT_DIR / rel
        if not file_path.is_file():
            raise FileNotFoundError(f"Required extension file is missing: {file_path}")

    manifest_xml = build_manifest_xml(pkg)
    ET.fromstring(CONTENT_TYPES_XML)
    ET.fromstring(manifest_xml)

    output_path.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(output_path, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        zf.writestr("[Content_Types].xml", CONTENT_TYPES_XML)
        zf.writestr("extension.vsixmanifest", manifest_xml)
        for rel in INCLUDED_FILES:
            zf.write(EXT_DIR / rel, f"extension/{rel}")

    # Verify the generated archive immediately.
    with zipfile.ZipFile(output_path, "r") as zf:
        assert zf.testzip() is None, "Corrupted VSIX archive"
        names = set(zf.namelist())
        expected = {"[Content_Types].xml", "extension.vsixmanifest"} | {
            f"extension/{rel}" for rel in INCLUDED_FILES
        }
        missing = expected - names
        assert not missing, f"VSIX archive missing files: {sorted(missing)}"

    return output_path


def main() -> int:
    pkg = json.loads((EXT_DIR / "package.json").read_text(encoding="utf-8"))
    default_name = f"{pkg['name']}-{pkg['version']}.vsix"

    parser = argparse.ArgumentParser(description="Build a .vsix package for the Ran VS Code extension.")
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        default=EXT_DIR / default_name,
        help=f"Output .vsix file path (default: editors/vscode/{default_name})",
    )
    args = parser.parse_args()
    out = package_vsix(args.output)
    print(f"Built VSIX package: {out} ({out.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
