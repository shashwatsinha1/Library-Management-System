#include "httplib.h"
#include <iostream>
#include <vector>
#include <string>
#include <stdexcept>
#include <algorithm>
#include <sstream>
#include <mutex>

using namespace std;
using namespace httplib;

// ============================================================
//  Simple JSON builder (no external dependency)
// ============================================================
static string jstr(const string& s) {
    string r = "\"";
    for (char c : s) {
        if (c == '"')  r += "\\\"";
        else if (c == '\\') r += "\\\\";
        else if (c == '\n') r += "\\n";
        else r += c;
    }
    r += "\"";
    return r;
}
static string jbool(bool b) { return b ? "true" : "false"; }
static string jint(int i)   { return to_string(i); }

// ============================================================
//  INTERFACE — LibraryOperations (Abstraction)
// ============================================================
class LibraryOperations {
public:
    virtual void issueBook(int studentId, int bookId)  = 0;
    virtual void returnBook(int studentId, int bookId) = 0;
    virtual ~LibraryOperations() {}
};

// ============================================================
//  BOOK CLASS
// ============================================================
class Book {
private:
    int    bookId;
    string bookName;
    string authorName;
    bool   available;
public:
    Book(int id, const string& name, const string& author)
        : bookId(id), bookName(name), authorName(author), available(true) {}

    int    getBookId()    const { return bookId; }
    string getBookName()  const { return bookName; }
    string getAuthorName()const { return authorName; }
    bool   isAvailable()  const { return available; }
    void   setAvailable(bool s) { available = s; }

    string toJSON() const {
        return "{\"bookId\":" + jint(bookId)
             + ",\"bookName\":"   + jstr(bookName)
             + ",\"authorName\":" + jstr(authorName)
             + ",\"available\":"  + jbool(available)
             + "}";
    }
};

// ============================================================
//  PERSON — Abstract Base Class
// ============================================================
class Person {
private:
    int    id;
    string name;
public:
    Person(int id, const string& name) : id(id), name(name) {}
    virtual ~Person() {}

    int    getId()   const { return id; }
    string getName() const { return name; }

    virtual string toJSON() const = 0;
};

// ============================================================
//  STUDENT — inherits Person (Polymorphism)
// ============================================================
class Student : public Person {
private:
    string       department;
    vector<int>  borrowedBookIds;
    static const int MAX_BORROW = 3;
public:
    Student(int id, const string& name, const string& dept)
        : Person(id, name), department(dept) {}

    string             getDepartment()     const { return department; }
    const vector<int>& getBorrowedBookIds()const { return borrowedBookIds; }
    bool canBorrow()                       const { return (int)borrowedBookIds.size() < MAX_BORROW; }

    bool hasBorrowed(int bookId) const {
        return find(borrowedBookIds.begin(), borrowedBookIds.end(), bookId) != borrowedBookIds.end();
    }
    void addBook(int bookId)    { borrowedBookIds.push_back(bookId); }
    void removeBook(int bookId) {
        borrowedBookIds.erase(
            remove(borrowedBookIds.begin(), borrowedBookIds.end(), bookId),
            borrowedBookIds.end());
    }

    string toJSON() const override {
        string ids = "[";
        for (size_t i = 0; i < borrowedBookIds.size(); i++) {
            if (i) ids += ",";
            ids += jint(borrowedBookIds[i]);
        }
        ids += "]";
        return "{\"studentId\":" + jint(getId())
             + ",\"name\":"       + jstr(getName())
             + ",\"department\":" + jstr(department)
             + ",\"borrowedBookIds\":" + ids
             + ",\"canBorrow\":"  + jbool(canBorrow())
             + "}";
    }
};

// ============================================================
//  LIBRARIAN — inherits Person (Polymorphism)
// ============================================================
class Librarian : public Person {
private:
    string employeeCode;
public:
    Librarian(int id, const string& name, const string& empCode)
        : Person(id, name), employeeCode(empCode) {}

    string getEmployeeCode() const { return employeeCode; }

    string toJSON() const override {
        return "{\"id\":"           + jint(getId())
             + ",\"name\":"         + jstr(getName())
             + ",\"employeeCode\":" + jstr(employeeCode)
             + "}";
    }
};

// ============================================================
//  LIBRARY — implements LibraryOperations
// ============================================================
class Library : public LibraryOperations {
private:
    vector<Book>    books;
    vector<Student> students;
    Librarian*      librarian;
    mutable mutex   mtx;  // thread safety for HTTP server

    Book*    findBook   (int id) { for (auto& b : books)    if (b.getBookId() == id) return &b; return nullptr; }
    Student* findStudent(int id) { for (auto& s : students) if (s.getId()    == id) return &s; return nullptr; }

public:
    Library() : librarian(new Librarian(1, "Dr. Meena Sharma", "LIB-001")) {}
    ~Library() { delete librarian; }

    // ---- Books ----
    string addBook(int id, const string& name, const string& author) {
        lock_guard<mutex> lock(mtx);
        if (findBook(id)) throw invalid_argument("Book ID " + to_string(id) + " already exists.");
        books.emplace_back(id, name, author);
        return books.back().toJSON();
    }

    string getAllBooks() const {
        lock_guard<mutex> lock(mtx);
        string r = "[";
        for (size_t i = 0; i < books.size(); i++) { if (i) r += ","; r += books[i].toJSON(); }
        return r + "]";
    }

    string searchByAuthor(const string& author) const {
        lock_guard<mutex> lock(mtx);
        string r = "["; bool first = true;
        string lc = author;
        transform(lc.begin(), lc.end(), lc.begin(), ::tolower);
        for (auto& b : books) {
            string bn = b.getAuthorName();
            transform(bn.begin(), bn.end(), bn.begin(), ::tolower);
            if (bn.find(lc) != string::npos) {
                if (!first) r += ",";
                r += b.toJSON(); first = false;
            }
        }
        return r + "]";
    }

    // ---- Students ----
    string addStudent(int id, const string& name, const string& dept) {
        lock_guard<mutex> lock(mtx);
        if (findStudent(id)) throw invalid_argument("Student ID " + to_string(id) + " already exists.");
        students.emplace_back(id, name, dept);
        return students.back().toJSON();
    }

    string getAllStudents() const {
        lock_guard<mutex> lock(mtx);
        string r = "[";
        for (size_t i = 0; i < students.size(); i++) { if (i) r += ","; r += students[i].toJSON(); }
        return r + "]";
    }

    string getStudent(int id) {
        lock_guard<mutex> lock(mtx);
        Student* s = findStudent(id);
        if (!s) throw invalid_argument("Student ID " + to_string(id) + " not found.");
        return s->toJSON();
    }

    // ---- Transactions (LibraryOperations interface) ----
    void issueBook(int studentId, int bookId) override {
        Student* s = findStudent(studentId);
        if (!s) throw invalid_argument("Student ID " + to_string(studentId) + " not found.");
        Book* b = findBook(bookId);
        if (!b) throw invalid_argument("Book ID " + to_string(bookId) + " not found.");
        if (!b->isAvailable()) throw runtime_error("Book \"" + b->getBookName() + "\" is already issued.");
        if (!s->canBorrow())   throw runtime_error("Student \"" + s->getName() + "\" reached max borrow limit (3).");
        b->setAvailable(false);
        s->addBook(bookId);
    }

    string issueBookJSON(int studentId, int bookId) {
        lock_guard<mutex> lock(mtx);
        Student* s = findStudent(studentId);
        if (!s) throw invalid_argument("Student ID " + to_string(studentId) + " not found.");
        Book* b = findBook(bookId);
        if (!b) throw invalid_argument("Book ID " + to_string(bookId) + " not found.");
        if (!b->isAvailable()) throw runtime_error("Book \"" + b->getBookName() + "\" is already issued.");
        if (!s->canBorrow())   throw runtime_error("Student \"" + s->getName() + "\" reached max borrow limit (3).");
        b->setAvailable(false);
        s->addBook(bookId);
        return "{\"message\":\"Book issued successfully\",\"book\":" + b->toJSON() + ",\"student\":" + s->toJSON() + "}";
    }

    void returnBook(int studentId, int bookId) override {
        Student* s = findStudent(studentId);
        if (!s) throw invalid_argument("Student ID " + to_string(studentId) + " not found.");
        Book* b = findBook(bookId);
        if (!b) throw invalid_argument("Book ID " + to_string(bookId) + " not found.");
        if (!s->hasBorrowed(bookId)) throw runtime_error("Student did not borrow this book.");
        b->setAvailable(true);
        s->removeBook(bookId);
    }

    string returnBookJSON(int studentId, int bookId) {
        lock_guard<mutex> lock(mtx);
        Student* s = findStudent(studentId);
        if (!s) throw invalid_argument("Student ID " + to_string(studentId) + " not found.");
        Book* b = findBook(bookId);
        if (!b) throw invalid_argument("Book ID " + to_string(bookId) + " not found.");
        if (!s->hasBorrowed(bookId)) throw runtime_error("Student did not borrow this book.");
        b->setAvailable(true);
        s->removeBook(bookId);
        return "{\"message\":\"Book returned successfully\",\"book\":" + b->toJSON() + ",\"student\":" + s->toJSON() + "}";
    }

    // ---- Librarian & Stats ----
    string getLibrarianJSON() const { return librarian->toJSON(); }

    string getStatsJSON() const {
        lock_guard<mutex> lock(mtx);
        int total    = books.size();
        int issued   = 0; for (auto& b : books) if (!b.isAvailable()) issued++;
        int students_total  = students.size();
        int students_active = 0; for (auto& s : students) if (!s.getBorrowedBookIds().empty()) students_active++;
        return "{\"totalBooks\":"      + jint(total)
             + ",\"issuedBooks\":"     + jint(issued)
             + ",\"availableBooks\":"  + jint(total - issued)
             + ",\"totalStudents\":"   + jint(students_total)
             + ",\"activeStudents\":"  + jint(students_active)
             + "}";
    }

    void seedData() {
        try { addBook(101, "The Great Gatsby",           "F. Scott Fitzgerald"); } catch(...) {}
        try { addBook(102, "To Kill a Mockingbird",      "Harper Lee"); }          catch(...) {}
        try { addBook(103, "1984",                       "George Orwell"); }        catch(...) {}
        try { addBook(104, "Data Structures in C++",     "Bjarne Stroustrup"); }    catch(...) {}
        try { addBook(105, "Clean Code",                 "Robert C. Martin"); }     catch(...) {}
        try { addBook(106, "Introduction to Algorithms", "Thomas H. Cormen"); }     catch(...) {}
        try { addStudent(1001, "Aarav Sharma", "Computer Science"); }               catch(...) {}
        try { addStudent(1002, "Priya Mehta",  "Electronics"); }                    catch(...) {}
        try { addStudent(1003, "Rohan Verma",  "Mechanical"); }                     catch(...) {}
        try { issueBookJSON(1001, 104); } catch(...) {}
        try { issueBookJSON(1001, 105); } catch(...) {}
        try { issueBookJSON(1002, 101); } catch(...) {}
    }
};

// ============================================================
//  Simple JSON body parser (key:value pairs)
// ============================================================
static string getJsonStr(const string& body, const string& key) {
    string pat = "\"" + key + "\"";
    auto pos = body.find(pat);
    if (pos == string::npos) return "";
    pos = body.find(':', pos);
    if (pos == string::npos) return "";
    pos = body.find('"', pos);
    if (pos == string::npos) return "";
    auto end = body.find('"', pos + 1);
    if (end == string::npos) return "";
    return body.substr(pos + 1, end - pos - 1);
}

static int getJsonInt(const string& body, const string& key) {
    string pat = "\"" + key + "\"";
    auto pos = body.find(pat);
    if (pos == string::npos) return -1;
    pos = body.find(':', pos);
    if (pos == string::npos) return -1;
    pos++; while (pos < body.size() && (body[pos]==' '||body[pos]=='\t')) pos++;
    string num;
    while (pos < body.size() && (isdigit(body[pos]) || body[pos]=='-')) num += body[pos++];
    return num.empty() ? -1 : stoi(num);
}

static void setHeaders(Response& res) {
    res.set_header("Access-Control-Allow-Origin", "*");
    res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    res.set_header("Access-Control-Allow-Headers", "Content-Type");
}

static void ok(Response& res, const string& json) {
    setHeaders(res);
    res.set_content(json, "application/json");
}

static void err(Response& res, int code, const string& msg) {
    setHeaders(res);
    res.status = code;
    res.set_content("{\"error\":" + jstr(msg) + "}", "application/json");
}

// ============================================================
//  MAIN — Start HTTP server
// ============================================================
int main() {
    Library library;
    
    Server svr;

    // CORS preflight
    svr.Options(".*", [](const Request&, Response& res) { setHeaders(res); });

    // ---- Books ----
    svr.Get("/api/books", [&](const Request&, Response& res) {
        ok(res, library.getAllBooks());
    });

    svr.Get("/api/books/search", [&](const Request& req, Response& res) {
        auto author = req.get_param_value("author");
        if (author.empty()) { err(res, 400, "author param required"); return; }
        ok(res, library.searchByAuthor(author));
    });

    svr.Post("/api/books", [&](const Request& req, Response& res) {
        try {
            int    id     = getJsonInt(req.body, "bookId");
            string name   = getJsonStr(req.body, "bookName");
            string author = getJsonStr(req.body, "authorName");
            if (id < 0 || name.empty() || author.empty()) { err(res, 400, "bookId, bookName, authorName required"); return; }
            res.status = 201;
            ok(res, library.addBook(id, name, author));
        } catch (const exception& e) { err(res, 409, e.what()); }
    });

    // ---- Students ----
    svr.Get("/api/students", [&](const Request&, Response& res) {
        ok(res, library.getAllStudents());
    });

    svr.Get(R"(/api/students/(\d+))", [&](const Request& req, Response& res) {
        try {
            int id = stoi(req.matches[1]);
            ok(res, library.getStudent(id));
        } catch (const exception& e) { err(res, 404, e.what()); }
    });

    svr.Post("/api/students", [&](const Request& req, Response& res) {
        try {
            int    id   = getJsonInt(req.body, "studentId");
            string name = getJsonStr(req.body, "name");
            string dept = getJsonStr(req.body, "department");
            if (id < 0 || name.empty() || dept.empty()) { err(res, 400, "studentId, name, department required"); return; }
            res.status = 201;
            ok(res, library.addStudent(id, name, dept));
        } catch (const exception& e) { err(res, 409, e.what()); }
    });

    // ---- Transactions ----
    svr.Post("/api/transactions/issue", [&](const Request& req, Response& res) {
        try {
            int sid = getJsonInt(req.body, "studentId");
            int bid = getJsonInt(req.body, "bookId");
            if (sid < 0 || bid < 0) { err(res, 400, "studentId and bookId required"); return; }
            ok(res, library.issueBookJSON(sid, bid));
        } catch (const exception& e) { err(res, 400, e.what()); }
    });

    svr.Post("/api/transactions/return", [&](const Request& req, Response& res) {
        try {
            int sid = getJsonInt(req.body, "studentId");
            int bid = getJsonInt(req.body, "bookId");
            if (sid < 0 || bid < 0) { err(res, 400, "studentId and bookId required"); return; }
            ok(res, library.returnBookJSON(sid, bid));
        } catch (const exception& e) { err(res, 400, e.what()); }
    });

    // ---- Librarian & Stats ----
    svr.Get("/api/librarian", [&](const Request&, Response& res) {
        ok(res, library.getLibrarianJSON());
    });

    svr.Get("/api/stats", [&](const Request&, Response& res) {
        ok(res, library.getStatsJSON());
    });

    svr.Get("/api/health", [&](const Request&, Response& res) {
        ok(res, "{\"status\":\"ok\",\"backend\":\"C++ OOP\"}");
    });

    cout << "\n  ****************************************************\n";
    cout << "  *   COLLEGE LIBRARY MANAGEMENT SYSTEM (C++ OOP)   *\n";
    cout << "  *   REST API running on http://localhost:3001      *\n";
    cout << "  ****************************************************\n\n";

    svr.listen("0.0.0.0", 3001);
    return 0;
}