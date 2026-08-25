// main.cpp   Jack Freeman  VT     ECE 3574  Jan 27 2026
//  main() for the project
#include <iostream>
#include <string>
#include <filesystem>
#include "Document.hpp"

static void testFile(const std::string& fname) {
    Document d(""); 
    int chars = d.load(fname);

    if (chars == -1) {
        std::cout << fname << " cannot be found in folder \n";
    } else {
        std::cout << fname << " has " << chars << " characters and " << d.numtokens() << " tokens\n";
    }
}

int main() {
    testFile("quick-brown-fox.txt");
    testFile("notthere.txt");
    testFile("holmes.txt");
    testFile("emptyfile.txt");
    return 0;
}

