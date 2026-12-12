ATD

All Type Data Filter Processing Unit

ATD is a command-line data processing tool written in C, designed to make working with different types of scientific and numerical data easier.

The goal of ATD is to provide a simple command-line environment where users can process datasets and inspect useful statistical information.

Features

- Signal Data Processing — Analyze signal datasets and calculate basic signal statistics.
- Numerical Dataset Processing — Calculate statistical properties of numerical datasets.
- IQ Data Processing — Dedicated processing support for IQ data.
- Coordinate Data Processing — Dedicated processing support for coordinate data.
- Interactive CLI Shell — Work with ATD through a command-line interface.
- File-Based Processing — Process data using files instead of manually entering large datasets.

Current Statistical Output

Depending on the selected processing mode, ATD can provide values such as:

- Sample count
- Mean
- Minimum and maximum
- RMS
- Median
- Range
- Population standard deviation
- Sorted numerical data

Built With

- C
- Standard C libraries
- Command-line interface

Build

If you have Clang installed, compile the source files:

clang atd.c shell.c -o atd -lm

Run:

./atd

Project Structure

ATD/
├── atd.c
├── shell.c
├── shell.h
├── README.md
└── LICENSE

Project Status

Version: 1.0.0
Status: Initial public release

ATD is an actively developing project. More processing capabilities and improvements may be introduced in future versions.

Limitations

- Processing capabilities depend on the selected data type.
- Output should be independently verified before being used in critical scientific research.
- This release is not intended to replace specialized scientific analysis software.

License

This project is licensed under the MIT License. See the "LICENSE" file for details.
