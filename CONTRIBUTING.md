# Contributing to Note++

Thanks for helping. Note++ is free software and stays free: everyone can use it, study it,
change it and share it under the GNU GPL version 3.

## How to contribute

1. Fork the repository and create a branch from `main`.
2. Build and run the tests:
   ```
   cmake -S . -B build -DNOTE_TESTS=ON && cmake --build build
   QT_QPA_PLATFORM=offscreen ./build/tests/note_tests
   ```
3. If your change is visible, retake the screenshots with
   `./build/tests/note_screenshots docs/screenshots`, look at each one before committing, and
   keep only the ones that changed.
4. Open a pull request against `main` explaining what it does and why.

Bug reports and ideas are welcome as issues, ideally with steps to reproduce and your macOS
version.

## Themes

A theme is one JSON file in `themes/`. The format is described in
[themes/README.md](themes/README.md). Themes added there ship with the next version.

## License of contributions

By sending a contribution you agree that it is released under the GNU GPL version 3 together
with the additional attribution term in [NOTICE](NOTICE), and you keep the copyright of what you
wrote. New source files should start with the same license header as the existing ones.
