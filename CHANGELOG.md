# Change Log
<!-- http://keepachangelog.com/ -->

## [Unreleased]

## [1.0.0] - 2026/12/08
- Stop uploading if any elements are wrongly formatted, can't be properly used or the Steamworks SDK refuses them
- Fixed regression off uploading process being finished notification not properly being caught
- Clarified some error messages
- Properly resolve paths for uploading properties
- Steam Uploader doesn't have to be used from the app directory anymore as it will internally automatically setup its working directory to itself
- Added a `--dry-run` arg to simulate the upload process without actually performing it
- Add an automatic timeout after 5 minutes of a failed upload

[unreleased]: https://github.com/PZ-Wiki-Modding/ZedScripts-LSP/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/PZ-Wiki-Modding/ZedScripts-LSP/releases/tag/v1.0.0