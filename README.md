
# ATD
### All Type Data Filter Processing Unit

ATD is a command-line data processing tool written in C. It provides a simple interactive environment for processing different types of scientific and numerical datasets.

The project aims to make basic data processing and statistical inspection easier through a lightweight command-line interface.

## Features

- **Signal Data Processing** — Process signal datasets and calculate useful statistical information.
- **Numerical Dataset Processing** — Analyze numerical datasets using statistical operations.
- **IQ Data Processing** — Dedicated processing mode for IQ datasets.
- **Coordinate Data Processing** — Dedicated processing mode for coordinate datasets.
- **Interactive CLI Shell** — Access processing features through an interactive command-line environment.
- **File-Based Processing** — Work with datasets stored in files.

## Statistical Output

Depending on the selected processing mode, ATD can provide:

- Sample count
- Mean
- Minimum and maximum
- RMS (Root Mean Square)
- Median
- Range
- Population standard deviation
- Sorted numerical data

## Requirements

- Clang or GCC compiler
- Standard C library
- Math library (`libm`)
- Linux or Termux environment

## Installation

Clone the repository:

```bash
git clone https://github.com/PRINCE-DEV80/aTDFPu-38S1-.git
```

Enter the project directory:

```bash
cd aTDFPu-38S1-
```

Compile the source files:

```bash
clang atd.c shell.c -o atd -lm
```

You can also use GCC:

```bash
gcc atd.c shell.c -o atd -lm
```

## Run

Execute the compiled program:

```bash
./atd
```

## Project Structure

```text
ATD/
├── atd.c
├── shell.c
├── shell.h
├── README.md
└── LICENSE
```

## Built With

- C
- Standard C libraries
- Clang / GCC
- Command-line interface

## Project Status

- **Version:** 1.0.0
- **Status:** Initial Public Release
- **Development:** Active

ATD is an actively developing project. Future releases may introduce additional processing capabilities, improvements, and optimizations.

## Limitations

- Processing capabilities depend on the selected data type.
- Statistical results should be independently verified before being used in critical scientific research.
- ATD is not intended to replace specialized scientific analysis software.
- This release focuses on basic data processing capabilities.

## Contributing

Contributions, suggestions, and bug reports are welcome.

If you find an issue or have an idea for improvement, feel free to open an issue or submit a pull request.

## License

This project is licensed under the MIT License.

See the [LICENSE](LICENSE) file for details.

---

**Developed by Prince**

GitHub: https://github.com/PRINCE-DEV80
