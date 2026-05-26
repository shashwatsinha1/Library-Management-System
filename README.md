# 📚 Library Management System

A full-featured Library Management System developed using **C++**, **Object-Oriented Programming (OOP)** principles, **cpp-httplib**, and a modern **HTML/CSS/JavaScript** frontend. The system allows librarians to manage books, students, book issuance, returns, and library statistics through a user-friendly web interface.

---

## 🚀 Features

### 📖 Book Management
- Add new books
- View all books
- Search books by author
- Track book availability

### 🎓 Student Management
- Register new students
- View student details
- Track borrowed books
- Enforce borrowing limits

### 🔄 Book Transactions
- Issue books to students
- Return borrowed books
- Prevent duplicate issuance
- Validate return operations

### 📊 Dashboard & Statistics
- Total books
- Available books
- Issued books
- Total students
- Active borrowers

### 👨‍💼 Librarian Module
- View librarian details
- Employee code management

---

## 🛠 Technologies Used

### Backend
- C++
- Object-Oriented Programming (OOP)
- cpp-httplib (HTTP Server)
- REST API Architecture

### Frontend
- HTML5
- CSS3
- JavaScript (Vanilla JS)

### Concepts Implemented
- Abstraction
- Encapsulation
- Inheritance
- Polymorphism
- Exception Handling
- STL Containers (Vector)
- RESTful APIs

---

## 📂 Project Structure

```text
Library Management System/
│
├── LibraryServer.cpp      # Backend REST API Server
├── httplib.h              # HTTP Library
├── index.html             # Frontend Interface
├── README.md
│
└── Screenshots/
```

---

## 🏗 Class Design

```text
Person (Abstract Class)
│
├── Student
│
└── Librarian

LibraryOperations (Interface)
│
└── Library

Book
```

---

## 🔗 REST API Endpoints

### Books

| Method | Endpoint |
|----------|----------|
| GET | /api/books |
| POST | /api/books |
| GET | /api/books/search?author=name |

### Students

| Method | Endpoint |
|----------|----------|
| GET | /api/students |
| POST | /api/students |
| GET | /api/students/{id} |

### Transactions

| Method | Endpoint |
|----------|----------|
| POST | /api/transactions/issue |
| POST | /api/transactions/return |

### Statistics

| Method | Endpoint |
|----------|----------|
| GET | /api/stats |
| GET | /api/librarian |
| GET | /api/health |

---

## ⚙️ Installation & Setup

### 1. Clone Repository

```bash
git clone https://github.com/yourusername/Library-Management-System.git
cd Library-Management-System
```

### 2. Compile Backend

```bash
g++ LibraryServer.cpp -std=c++17 -pthread -lws2_32 -o library_server
```

### 3. Run Backend

```bash
./library_server
```

or on Windows PowerShell:

```powershell
.\library_server.exe
```

Server runs at:

```text
http://localhost:3001
```

### 4. Launch Frontend

Open:

```text
index.html
```

in any modern browser.

---

## 📋 Business Rules

- A student can borrow a maximum of **3 books**
- An issued book cannot be issued again until returned
- Only borrowed books can be returned
- Duplicate Book IDs are not allowed
- Duplicate Student IDs are not allowed

---

## 🎯 Learning Outcomes

This project demonstrates:

- Object-Oriented Programming in C++
- REST API Development
- Client-Server Architecture
- HTTP Request Handling
- Frontend & Backend Integration
- Data Validation and Error Handling

---

## 📸 Screenshots

Add screenshots of:

- Dashboard
- Book Management
- Student Management
- Issue Book Page
- Return Book Page

inside a `Screenshots` folder and reference them here.

---

## 👨‍💻 Author

**Shashwat Sinha**

B.Tech Computer Science Engineering  
Galgotias University

### Skills
- C++
- Data Structures & Algorithms
- OOP
- MySQL
- Flask
- REST APIs
- Web Development

---

## ⭐ Future Enhancements

- Database Integration (MySQL/MongoDB)
- Authentication & Authorization
- Fine Calculation System
- Persistent Data Storage
- Book Categories & ISBN Support
- Student Login Portal
- Admin Dashboard
- Report Generation

---

## 📄 License

This project is developed for educational and learning purposes.
