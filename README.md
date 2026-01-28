# 🎵 MP3 Tag Reader & Editor (ID3v2)

A C-based project to **view** and **edit** metadata (ID3v2 tags) in MP3 files.
Supports reading tag information such as **Title, Artist, Album, Year, Genre, Comment**, and allows modifying them.

---

## 📌 Features

### ✅ **View MP3 Metadata**

Displays all ID3v2 tags from an MP3 file:

* Title
* Artist
* Album
* Year
* Genre
* Comment

### ✏️ **Edit MP3 Metadata**

Allows updating the following tags:

* `-t` → Title
* `-a` → Artist
* `-A` → Album
* `-y` → Year
* `-g` → Genre
* `-c` → Comment

### 💡 **Help Menu**

Shows available operations, usage format, and sub-tag options.

---

## 📁 Project Structure

```
MP3-Tag-Reader/
│
├── mp3_main.c          # Main driver file
├── mp3_view.c          # Code for displaying MP3 tag details
├── mp3_edit.c          # Code for editing MP3 tags
├── id3v2.h             # Function prototypes and tag structures
├── types.h             # Enum definitions (Status, OperationType)
├── common.h            # Header sizes and constants
├── sample.mp3          # Test MP3 file (not included here)
└── README.md           # Project documentation

```

---

## 🎯 Usage

### 📍 **View MP3 Tags**
ḍḍḍ
```
./a.out -v <mp3_file.mp3>
```

**Example**

```
./a.out -v song.mp3
```

---

### ✏️ **Edit MP3 Tags**

```
./a.out -e <subtag> <new_data> <mp3_file.mp3>
```

**Examples**

```
./a.out -e -t "New Title" song.mp3
./a.out -e -a "New Artist" song.mp3
```

---

## 🔧 Sub-Tag Options (for -e)

| Subtag | Meaning |
| ------ | ------- |
| `-t`   | Title   |
| `-a`   | Artist  |
| `-A`   | Album   |
| `-y`   | Year    |
| `-g`   | Genre   |
| `-c`   | Comment |

---

## 🆘 Help Menu

Run:

```
./a.out --help
```

Displays:

* View command format
* Edit command format
* Subtag details

---

## 🛠️ Compilation

Compile using:

```
gcc mp3_main.c view.c edit.c -o a.out
```

*(Add more `.c` files if needed)*

---

## 🚀 How It Works Internally

* Reads the **ID3v2 header (10 bytes)**
* Iterates through **frame headers (TIT2, TPE1, TALB, etc.)**
* For editing:

  * open original → copy everything → modify → close → rename

* For viewing:

  * Extracts and prints each tag's content

---

## 🧪 Example Output

```
TITLE   : Believer
ARTIST  : Imagine Dragons
ALBUM   : Evolve
YEAR    : 2017
GENRE   : Rock
COMMENT : Great song!
```

---

## 👩‍💻 Author

**GADDAM MANISHA**
Trainee in Embedded C at Emertxe Institute. 
Department of ECE, JCT College of Engineering and Technology,Coimbatore,Tamil Nadu.

---

## 🪪 License

This project is open-source and free to use for learning and research.