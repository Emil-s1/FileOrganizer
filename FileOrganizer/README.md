# File Organizer (C++17)

A small Windows-friendly utility that sorts files in a chosen folder into categories.

## Features

- Sorts images, videos, music, documents, archives, and other files.
- Shows a preview before changing anything.
- Requires the user to type `YES` before moving files.
- Never overwrites an existing destination file; conflicting files are skipped.
- Does not delete files.
- Measures the automatic run time.
- Optionally compares the automatic time with a manually measured time.
- Appends results to `organizer_metrics.csv`.

## Categories

| Folder | Example extensions |
|---|---|
| Images | `.jpg`, `.jpeg`, `.png`, `.gif`, `.bmp`, `.webp` |
| Videos | `.mp4`, `.mkv`, `.avi`, `.mov`, `.wmv` |
| Music | `.mp3`, `.wav`, `.flac`, `.ogg`, `.m4a` |
| Documents | `.pdf`, `.docx`, `.txt`, `.xlsx`, `.pptx`, `.csv` |
| Archives | `.zip`, `.rar`, `.7z`, `.tar`, `.gz` |
| Other | Any extension not listed above |

## Requirements

- Windows 10/11
- A C++17 compiler (for example, MinGW-w64 g++ or Visual Studio 2022)

## Compile with MinGW-w64

Open Command Prompt in the folder containing `main.cpp` and run:

```bash
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o FileOrganizer.exe
```

Then start it:

```bash
FileOrganizer.exe
```

## Compile with Visual Studio 2022

Create a Console App project, replace the generated source with `main.cpp`, and set the language standard to C++17 or later:

**Project Properties → C/C++ → Language → C++ Language Standard → ISO C++17 Standard (/std:c++17)**

Build and run the project.

## How to use

1. Run the program.
2. Paste the path to the folder you want to organize. Quotes around the path are accepted.
3. Enter the manual sorting time in seconds, if you have measured it. Enter `0` if you have not.
4. Review the preview.
5. Type `YES` to confirm, or anything else to cancel.
6. Read the result and find `organizer_metrics.csv` in the program's current working directory.

The program only processes files directly inside the selected folder; it does not recursively scan subfolders.

## Measuring effectiveness

For a fair comparison:

1. Time how long it takes to sort a comparable set of files manually.
2. Run File Organizer on a comparable set and use its measured automatic time.
3. Compare the values recorded in `organizer_metrics.csv`.

Do not invent the manual time: enter the value you actually measured.

Formula:

```text
Time saved = Manual time - Automatic time
```

## Safety notes

- The program previews planned moves and waits for confirmation.
- It does not overwrite files with the same name.
- It does not delete files.
- Test it first on a temporary folder containing copies of a few files.
