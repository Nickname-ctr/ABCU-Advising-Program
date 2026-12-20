//============================================================================
// Name        : ProjectTwo.cpp
// Author      : Eden Vertus
// Version     : 1.7
//============================================================================

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace std;

//============================================================================
// Global definitions visible to all methods and classes
//============================================================================

// forward declarations
string trim(const string& text);
string toUpper(string text);

// define a structure to hold course information
struct Course {
    string courseNumber; // unique identifier, e.g. CSCI200
    string title;
    vector<string> prerequisites; // course numbers only, may be empty
    Course() {
    }
};

void displayCourse(const Course& course, const vector<Course>& courses);

//============================================================================
// Static methods used for testing
//============================================================================

/**
 * Remove leading and trailing whitespace from a string. This also removes
 * the '\r' left behind by Windows (CRLF) line endings.
 *
 * @param text the string to trim
 * @return a trimmed copy of the string
 */
string trim(const string& text) {
    size_t start = 0;
    size_t end = text.size();

    while (start < end && isspace(static_cast<unsigned char>(text[start]))) {
        ++start;
    }
    while (end > start && isspace(static_cast<unsigned char>(text[end - 1]))) {
        --end;
    }
    return text.substr(start, end - start);
}

/**
 * Convert a string to upper case so course numbers can be compared
 * without regard to case (csci400 matches CSCI400)
 *
 * @param text the string to convert
 * @return an upper case copy of the string
 */
string toUpper(string text) {
    for (size_t i = 0; i < text.size(); ++i) {
        text[i] = static_cast<char>(toupper(static_cast<unsigned char>(text[i])));
    }
    return text;
}

/**
 * Search the container for a course with the given course number
 *
 * @param courses the container to search
 * @param courseNumber the course number to find (not case sensitive)
 * @return index of the course, or -1 if it was not found
 */
int findCourse(const vector<Course>& courses, string courseNumber) {
    courseNumber = toUpper(trim(courseNumber));

    for (size_t i = 0; i < courses.size(); ++i) {
        if (courses[i].courseNumber == courseNumber) {
            return (int)i;
        }
    }
    return -1;
}

/**
 * Display the course information to the console (std::out)
 *
 * @param course struct containing the course info
 * @param courses container used to look up the titles of the prerequisites
 */
void displayCourse(const Course& course, const vector<Course>& courses) {
    cout << course.courseNumber << ", " << course.title << endl;

    // A course may have 0, 1, or more prerequisites
    if (course.prerequisites.empty()) {
        cout << "Prerequisites: None" << endl;
        return;
    }

    // Prerequisite course numbers, comma separated (matches the sample output)
    cout << "Prerequisites: ";
    for (size_t i = 0; i < course.prerequisites.size(); ++i) {
        if (i > 0) {
            cout << ", ";
        }
        cout << course.prerequisites[i];
    }
    cout << endl;

    // Prerequisite course numbers and titles
    for (size_t i = 0; i < course.prerequisites.size(); ++i) {
        int index = findCourse(courses, course.prerequisites[i]);
        cout << "  " << course.prerequisites[i] << ", ";
        if (index >= 0) {
            cout << courses[index].title << endl;
        }
        else {
            cout << "(title unavailable)" << endl;
        }
    }
    return;
}

/**
 * Load a CSV file containing courses into a container
 *
 * Each line has the form:
 *   courseNumber,title,prerequisite1,prerequisite2,...,prerequisiteN
 *
 * @param csvPath the path to the CSV file to load
 * @param courses address of the container to fill. It is only replaced when
 *                the file loads successfully.
 * @return true if at least one course was loaded, false otherwise
 */
bool loadCourses(string csvPath, vector<Course>& courses) {
    cout << "Loading CSV file " << csvPath << endl;

    ifstream file(csvPath.c_str());
    if (!file.is_open()) {
        cout << "Error: could not open file " << csvPath << endl;
        return false;
    }

    // Define a vector data structure to hold the collection of courses.
    // Loading into a temporary keeps the old data if this file turns out bad.
    vector<Course> loaded;

    string line;
    int lineNumber = 0;

    // loop to read rows of a CSV file
    while (getline(file, line)) {
        ++lineNumber;
        line = trim(line);
        if (line.empty()) {
            continue; // ignore blank lines
        }

        // Split the line into comma separated fields
        vector<string> fields;
        string field;
        stringstream stream(line);
        while (getline(stream, field, ',')) {
            fields.push_back(trim(field));
        }

        // Every line needs at least a course number and a title
        if (fields.size() < 2 || fields[0].empty() || fields[1].empty()) {
            cout << "Warning: line " << lineNumber
                << " is missing a course number or title, skipped" << endl;
            continue;
        }

        // Create a data structure and add to the collection of courses
        Course course;
        course.courseNumber = toUpper(fields[0]);
        course.title = fields[1];

        // Everything after the title is a prerequisite. Empty fields
        // (from trailing commas) are ignored.
        for (size_t i = 2; i < fields.size(); ++i) {
            if (!fields[i].empty()) {
                course.prerequisites.push_back(toUpper(fields[i]));
            }
        }

        // Course numbers must be unique
        if (findCourse(loaded, course.courseNumber) >= 0) {
            cout << "Warning: line " << lineNumber << " repeats course "
                << course.courseNumber << ", skipped" << endl;
            continue;
        }

        // push this course to the end
        loaded.push_back(course);
    }
    file.close();

    if (loaded.empty()) {
        cout << "Error: no valid course data found in " << csvPath << endl;
        return false;
    }

    // Every prerequisite should be a course that exists in the file
    for (size_t i = 0; i < loaded.size(); ++i) {
        for (size_t j = 0; j < loaded[i].prerequisites.size(); ++j) {
            if (findCourse(loaded, loaded[i].prerequisites[j]) < 0) {
                cout << "Warning: " << loaded[i].courseNumber
                    << " lists prerequisite " << loaded[i].prerequisites[j]
                    << ", which is not in the file" << endl;
            }
        }
    }

    courses = loaded;
    return true;
}

/**
 * Partition the vector of courses into two parts, low and high, using the
 * middle element's course number as the pivot (Hoare partition scheme).
 *
 * After this call every course in [begin, returned index] has a course number
 * that is <= the pivot, and every course after the returned index has a
 * course number that is >= the pivot.
 *
 * @param courses Address of the vector<Course> instance to be partitioned
 * @param begin Beginning index to partition
 * @param end Ending index to partition
 * @return index of the last element in the low partition
 */
int partition(vector<Course>& courses, int begin, int end) {
    // low and high start at the outer edges of the range and move inward
    int low = begin;
    int high = end;

    // Pick the middle element's course number as the pivot
    int middlePoint = begin + (end - begin) / 2;
    string pivot = courses[middlePoint].courseNumber;

    bool done = false;
    while (!done) {
        // Move low right until it finds a course that belongs in the high side
        while (courses[low].courseNumber < pivot) {
            ++low;
        }

        // Move high left until it finds a course that belongs in the low side
        while (pivot < courses[high].courseNumber) {
            --high;
        }

        // If the indexes have met or crossed, everything is partitioned
        if (low >= high) {
            done = true;
        }
        else {
            // Otherwise both courses are on the wrong side, so swap them and
            // move both indexes closer together
            swap(courses[low], courses[high]);
            ++low;
            --high;
        }
    }

    // high is now the last index of the low partition
    return high;
}

/**
 * Perform a quick sort on course number (alphanumeric, lowest to highest)
 * Average performance: O(n log(n))
 * Worst case performance O(n^2))
 *
 * @param courses address of the vector<Course> instance to be sorted
 * @param begin the beginning index to sort on
 * @param end the ending index to sort on
 */
void quickSort(vector<Course>& courses, int begin, int end) {
    int mid = 0;

    // Base case: zero or one element in range is already sorted
    if (begin >= end) {
        return;
    }

    // Partition so that mid is the last element of the low partition
    mid = partition(courses, begin, end);

    // Recursively sort the low partition (begin to mid)
    quickSort(courses, begin, mid);

    // Recursively sort the high partition (mid + 1 to end)
    quickSort(courses, mid + 1, end);
}

/**
 * Sort the courses by course number and print them to the console
 *
 * @param courses address of the vector<Course> instance to be sorted and shown
 */
void displayCourseList(vector<Course>& courses) {
    // Guard against an empty vector: size() - 1 would be -1
    if (!courses.empty()) {
        quickSort(courses, 0, (int)courses.size() - 1);
    }

    cout << "Here is a sample schedule:" << endl << endl;
    for (size_t i = 0; i < courses.size(); ++i) {
        cout << courses[i].courseNumber << ", " << courses[i].title << endl;
    }
    return;
}

/**
 * Print the menu of options
 */
void displayMenu() {
    cout << endl;
    cout << "   1. Load Data Structure." << endl;
    cout << "   2. Print Course List." << endl;
    cout << "   3. Print Course." << endl;
    cout << "   9. Exit" << endl;
    cout << endl;
    return;
}

/**
 * The one and only main() method
 */
int main() {

    // Define a vector to hold all the courses
    vector<Course> courses;

    // true once option 1 has loaded the data successfully
    bool loaded = false;

    cout << "Welcome to the course planner." << endl;

    // Menu choice is read as text so letters or blank input cannot break cin
    string input = "";
    while (input != "9") {
        displayMenu();
        cout << "What would you like to do? ";
        if (!getline(cin, input)) {
            break; // end of input (e.g. Ctrl+D), exit cleanly
        }
        input = trim(input);

        if (input == "1") {
            // Prompt for the name of the file that holds the course data
            string csvPath;
            cout << "Enter the name of the course data file: ";
            getline(cin, csvPath);
            csvPath = trim(csvPath);

            if (csvPath.empty()) {
                cout << "Error: no file name entered." << endl;
            }
            else if (loadCourses(csvPath, courses)) {
                loaded = true;
                cout << courses.size() << " courses read" << endl;
            }

        }
        else if (input == "2") {
            // The data must be loaded before it can be printed
            if (!loaded) {
                cout << "Please load the data structure first (option 1)." << endl;
            }
            else {
                displayCourseList(courses);
            }

        }
        else if (input == "3") {
            if (!loaded) {
                cout << "Please load the data structure first (option 1)." << endl;
            }
            else {
                string courseNumber;
                cout << "What course do you want to know about? ";
                getline(cin, courseNumber);

                int index = findCourse(courses, courseNumber);
                if (index < 0) {
                    cout << "Course " << trim(courseNumber) << " was not found." << endl;
                }
                else {
                    displayCourse(courses[index], courses);
                }
            }

        }
        else if (input != "9") {
            cout << input << " is not a valid option." << endl;
        }
    }

    cout << "Thank you for using the course planner!" << endl;

    return 0;
}
