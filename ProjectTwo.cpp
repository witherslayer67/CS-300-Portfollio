#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

//============================================================================
// Data Structures
//============================================================================

/**
 * Structure to hold course details and prerequisite course numbers.
 */
struct Course {
    string courseNumber;
    string title;
    vector<string> prerequisites;
};

/**
 * Internal node structure for the Binary Search Tree.
 */
struct Node {
    Course course;
    Node* left;
    Node* right;

    Node() : left(nullptr), right(nullptr) {}

    explicit Node(const Course& aCourse)
        : course(aCourse), left(nullptr), right(nullptr) {}
};

//============================================================================
// String Helper Functions
//============================================================================

/**
 * Removes leading and trailing whitespace (including '\r' and '\n').
 */
string trim(const string& str) {
    size_t start = 0;
    while (start < str.size() &&
           isspace(static_cast<unsigned char>(str[start]))) {
        ++start;
    }

    size_t end = str.size();
    while (end > start &&
           isspace(static_cast<unsigned char>(str[end - 1]))) {
        --end;
    }

    return str.substr(start, end - start);
}

/**
 * Converts a string to uppercase for case-insensitive course lookups.
 */
string toUpperCase(const string& str) {
    string upper = str;
    for (char& ch : upper) {
        ch = static_cast<char>(toupper(static_cast<unsigned char>(ch)));
    }
    return upper;
}

//============================================================================
// Binary Search Tree Class Definition
//============================================================================

/**
 * Binary Search Tree storing Course objects ordered alphanumerically
 * by courseNumber (e.g., CSCI100 < CSCI101 < ... < MATH201).
 */
class CourseBST {
private:
    Node* root;

    void addNode(Node* node, const Course& course);
    void inOrder(Node* node) const;
    void destroyTree(Node* node);

public:
    CourseBST();
    virtual ~CourseBST();

    void Insert(const Course& course);
    void PrintCourseList() const;
    const Course* Search(const string& courseNumber) const;
    void Clear();
    bool IsEmpty() const;
};

CourseBST::CourseBST() : root(nullptr) {}

CourseBST::~CourseBST() {
    destroyTree(root);
    root = nullptr;
}

void CourseBST::destroyTree(Node* node) {
    if (node != nullptr) {
        destroyTree(node->left);
        destroyTree(node->right);
        delete node;
    }
}

void CourseBST::Clear() {
    destroyTree(root);
    root = nullptr;
}

bool CourseBST::IsEmpty() const {
    return root == nullptr;
}

void CourseBST::Insert(const Course& course) {
    if (course.courseNumber.empty()) {
        return;
    }

    if (root == nullptr) {
        root = new Node(course);
    } else {
        addNode(root, course);
    }
}

void CourseBST::addNode(Node* node, const Course& course) {
    if (node == nullptr) {
        return;
    }

    if (course.courseNumber < node->course.courseNumber) {
        if (node->left == nullptr) {
            node->left = new Node(course);
        } else {
            addNode(node->left, course);
        }
    } else if (course.courseNumber > node->course.courseNumber) {
        if (node->right == nullptr) {
            node->right = new Node(course);
        } else {
            addNode(node->right, course);
        }
    } else {
        // Replace existing course entry if duplicate courseNumber is encountered
        node->course = course;
    }
}

void CourseBST::inOrder(Node* node) const {
    if (node != nullptr) {
        inOrder(node->left);
        cout << node->course.courseNumber << ", " << node->course.title << endl;
        inOrder(node->right);
    }
}

void CourseBST::PrintCourseList() const {
    inOrder(root);
}

const Course* CourseBST::Search(const string& courseNumber) const {
    string target = toUpperCase(trim(courseNumber));
    Node* current = root;

    while (current != nullptr) {
        if (current->course.courseNumber == target) {
            return &(current->course);
        }
        if (target < current->course.courseNumber) {
            current = current->left;
        } else {
            current = current->right;
        }
    }

    return nullptr;
}

//============================================================================
// Course Loading and Display Functions
//============================================================================

/**
 * Parses a single CSV line into a Course object.
 * Expected format: courseNumber,title,[prereq1,prereq2,...]
 */
bool parseCourseLine(const string& line, Course& course) {
    string cleanedLine = trim(line);
    if (cleanedLine.empty()) {
        return false;
    }

    // Strip UTF-8 BOM if present at the beginning of the file
    if (cleanedLine.size() >= 3 &&
        static_cast<unsigned char>(cleanedLine[0]) == 0xEF &&
        static_cast<unsigned char>(cleanedLine[1]) == 0xBB &&
        static_cast<unsigned char>(cleanedLine[2]) == 0xBF) {
        cleanedLine = cleanedLine.substr(3);
    }

    stringstream ss(cleanedLine);
    string token;
    vector<string> fields;

    while (getline(ss, token, ',')) {
        fields.push_back(trim(token));
    }

    // A valid course line must have at least a course number and a title
    if (fields.size() < 2 || fields[0].empty() || fields[1].empty()) {
        return false;
    }

    course = Course();
    course.courseNumber = toUpperCase(fields[0]);
    course.title = fields[1];

    for (size_t i = 2; i < fields.size(); ++i) {
        if (!fields[i].empty()) {
            course.prerequisites.push_back(toUpperCase(fields[i]));
        }
    }

    return true;
}

/**
 * Loads course data from a CSV file into the Binary Search Tree.
 */
bool loadCoursesFromFile(const string& fileName, CourseBST& bst) {
    ifstream inputFile(fileName);
    if (!inputFile.is_open()) {
        cout << "Error: Unable to open file \"" << fileName
             << "\". Please check the file name and path." << endl;
        return false;
    }

    // Clear previous records so reloading does not leave stale entries
    bst.Clear();

    string line;
    int lineNumber = 0;
    int loadedCount = 0;

    while (getline(inputFile, line)) {
        ++lineNumber;
        if (trim(line).empty()) {
            continue;
        }

        Course course;
        if (parseCourseLine(line, course)) {
            bst.Insert(course);
            ++loadedCount;
        } else {
            cout << "Warning: Skipping malformed record on line "
                 << lineNumber << "." << endl;
        }
    }

    inputFile.close();

    if (loadedCount == 0) {
        cout << "Error: No valid course records found in \"" << fileName
             << "\"." << endl;
        return false;
    }

    cout << "Successfully loaded " << loadedCount << " courses." << endl;
    return true;
}

/**
 * Displays a single course's number, title, and prerequisites
 * (including each prerequisite's course number and title).
 */
void displayCourseDetails(const Course& course, const CourseBST& bst) {
    cout << course.courseNumber << ", " << course.title << endl;

    if (course.prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
        return;
    }

    cout << "Prerequisites: ";
    for (size_t i = 0; i < course.prerequisites.size(); ++i) {
        const string& prereqNum = course.prerequisites[i];
        const Course* prereqCourse = bst.Search(prereqNum);

        if (prereqCourse != nullptr) {
            cout << prereqCourse->courseNumber << " (" << prereqCourse->title << ")";
        } else {
            cout << prereqNum << " (Title not found)";
        }

        if (i + 1 < course.prerequisites.size()) {
            cout << ", ";
        }
    }
    cout << endl;
}

/**
 * Displays the main menu options.
 */
void displayMenu() {
    cout << "1. Load Data Structure." << endl;
    cout << "2. Print Course List." << endl;
    cout << "3. Print Course." << endl;
    cout << "9. Exit" << endl;
    cout << "What would you like to do? ";
}

//============================================================================
// Main Entry Point
//============================================================================

int main() {
    CourseBST courseTree;
    bool isDataLoaded = false;
    int choice = 0;

    cout << "Welcome to the course planner." << endl;

    while (choice != 9) {
        displayMenu();

        if (!(cin >> choice)) {
            // Clear invalid non-integer input and discard the rest of the line
            cin.clear();
            string badInput;
            getline(cin, badInput);
            cout << trim(badInput) << " is not a valid option." << endl;
            continue;
        }

        // Consume trailing newline before any subsequent getline calls
        cin.ignore();

        switch (choice) {
            case 1: {
                string fileName;
                cout << "Enter the course data file name: ";
                getline(cin, fileName);
                fileName = trim(fileName);

                if (fileName.empty()) {
                    cout << "Error: File name cannot be empty." << endl;
                } else {
                    isDataLoaded = loadCoursesFromFile(fileName, courseTree);
                }
                break;
            }

            case 2: {
                if (!isDataLoaded || courseTree.IsEmpty()) {
                    cout << "Please load course data first (Option 1)." << endl;
                } else {
                    cout << "Here is a schedule:" << endl;
                    courseTree.PrintCourseList();
                }
                break;
            }

            case 3: {
                if (!isDataLoaded || courseTree.IsEmpty()) {
                    cout << "Please load course data first (Option 1)." << endl;
                } else {
                    string courseQuery;
                    cout << "What course do you want to know about? ";
                    getline(cin, courseQuery);

                    const Course* foundCourse = courseTree.Search(courseQuery);
                    if (foundCourse != nullptr) {
                        displayCourseDetails(*foundCourse, courseTree);
                    } else {
                        cout << "Course \"" << trim(courseQuery)
                             << "\" was not found." << endl;
                    }
                }
                break;
            }

            case 9:
                cout << "Thank you for using the course planner!" << endl;
                break;

            default:
                cout << choice << " is not a valid option." << endl;
                break;
        }
    }

    return 0;
}