#include <glm/glm.hpp>

#include <vector>
#include <deque>

struct Page {
    std::string title;
    std::string description;
    std::vector<std::string> options;
    std::vector<std::string> textLines;
    int id = 0;
};