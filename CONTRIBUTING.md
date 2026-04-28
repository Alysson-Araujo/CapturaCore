# Contributing to CapturaCore

Thank you for considering contributing to the project.

## How to Contribute
- Open an issue to discuss bugs, improvements or new features.
- Fork the repository and create a descriptive branch.
- Keep commits small and focused.
- Open a Pull Request explaining the context, changes, and how to validate them.

## Development Setup
- Requirements: Windows 10/11, Visual Studio 2022 (or Build Tools), CMake, Qt 6.
- Configure and build by following `README.md` and `COMO_COMPILAR.md`.

## Code Style
- Language: C++20.
- Keep the naming conventions already used in the project.
- Prefer small roles with single responsibility.
- Avoid obvious comments; Document only non-trivial parts.

## Tests
- Whenever possible, add or update tests under `tests/`.
- Run the tests before opening a PR:

```batch
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

## Pull Requests
- Describe the problem and the solution.
- Include reproduction/validation steps.
- If there is a visual change, include screenshots or a short GIF.
- Check that the relevant documentation has been updated.

## Code of Conduct
By participating, you agree to `CODE_OF_CONDUCT.md`.
