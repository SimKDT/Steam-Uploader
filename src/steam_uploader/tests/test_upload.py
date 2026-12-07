import sys
import subprocess
from pathlib import Path

import logging
logging.basicConfig(
    format="%(asctime)s - %(levelname)s - %(message)s",
    level=logging.INFO
)

APP_ID = "108600"
WORKSHOP_ID = "3852052997"



PROJECT_DIR = Path(__file__).parent.parent.parent.parent
TESTS_DIR = PROJECT_DIR / "tests"

# retrieve uploader plateform
IS_WINDOWS = sys.platform.startswith("win")
IS_LINUX = sys.platform.startswith("linux")
if IS_WINDOWS:
    STEAM_UPLOADER = PROJECT_DIR / "build" / "bin" / "SteamUploader.exe"
elif IS_LINUX:
    STEAM_UPLOADER = PROJECT_DIR / "build" / "bin" / "SteamUploader"
else:
    raise RuntimeError("Unsupported platform")

# verify built
if not STEAM_UPLOADER.exists():
    # not built, call build based on plateform
    logging.info("SteamUploader not found, building...")
    if IS_WINDOWS:
        subprocess.run(
            ["make", "windows"]
        )
        logging.info("Build completed for Windows")
    elif IS_LINUX:
        subprocess.run(
            ["make", "linux"]
        )
        logging.info("Build completed for Linux")
    else:
        raise RuntimeError("Unsupported platform")
else:
    logging.info("SteamUploader found, no build needed")

DEFAULT_COMMAND = [
        str(STEAM_UPLOADER),
    "-a", APP_ID,
    "-w", WORKSHOP_ID
]



def test_upload_content():
    print()
    logging.info("Starting simple upload test")
    command = DEFAULT_COMMAND.copy()
    command += [
        "-c", str(TESTS_DIR / "simple_mod"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

def test_upload_tags():
    print()
    logging.info("Starting upload with tags")
    command = DEFAULT_COMMAND.copy()
    command += [
        "--tags", "Animals,Build 42",
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

def test_upload_visibility():
    print()
    logging.info("Starting upload with visibility")
    # public
    command = DEFAULT_COMMAND.copy()
    command += [
        "--visibility", "0",
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

    # friends only
    command = DEFAULT_COMMAND.copy()
    command += [
        "--visibility", "1",
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

    # public
    command = DEFAULT_COMMAND.copy()
    command += [
        "--visibility", "3",
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

    # hidden
    command = DEFAULT_COMMAND.copy()
    command += [
        "--visibility", "2",
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

def test_upload_title():
    print()
    logging.info("Starting upload with title")
    command = DEFAULT_COMMAND.copy()
    command += [
        "--title", "SteamUploader test mod",
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

def test_upload_preview():
    print()
    logging.info("Starting upload with preview")
    preview_test_dir = TESTS_DIR / "preview_test"
    # small preview image
    command = DEFAULT_COMMAND.copy()
    command += [
        "--preview", str(preview_test_dir / "small-ariral.gif"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

    # too big preview image
    command = DEFAULT_COMMAND.copy()
    command += [
        "--preview", str(preview_test_dir / "too-big-ariral.gif"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 1

def test_upload_description():
    print()
    logging.info("Starting upload with description")
    command = DEFAULT_COMMAND.copy()
    command += [
        "--description", str(TESTS_DIR / "description_test" / "description.bbcode"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 0

def test_upload_inexisting_paths():
    print()
    logging.info("Starting upload with inexisting content")
    # content
    command = DEFAULT_COMMAND.copy()
    command += [
        "-c", str(TESTS_DIR / "inexisting_mod"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 1

    # preview
    command = DEFAULT_COMMAND.copy()
    command += [
        "--preview", str(TESTS_DIR / "inexisting_preview.gif"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 1

    # description
    command = DEFAULT_COMMAND.copy()
    command += [
        "--description", str(TESTS_DIR / "inexisting_description.txt"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 1

    # patch note
    command = DEFAULT_COMMAND.copy()
    command += [
        "--patchNote", str(TESTS_DIR / "inexisting_patch_note.txt"),
    ]
    result = subprocess.run(command)
    assert result.returncode == 1

def test_dry_run():
    print()
    logging.info("Starting upload with dry run")
    command = DEFAULT_COMMAND.copy()
    command += [
        "--dry-run",
    ]
    result = subprocess.run(command)
    assert result.returncode == 0


if __name__ == "__main__":
    test_upload_content()
    test_upload_tags()
    test_upload_visibility()
    test_upload_title()
    test_upload_preview()
    test_upload_description()
    test_upload_inexisting_paths()
    test_dry_run()