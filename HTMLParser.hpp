#pragma once

#include <string>
#include <vector>

using namespace std;

class HTMLParser {
public:
    // Extract all URLs from HTML content, resolved relative to baseUrl
    static vector<string> extract_links(const string& baseUrl, const string& htmlContent);

    // Resolve relative URL relative to base URL
    static string resolve_url(const string& baseUrl, const string& relativeUrl);

    // Clean URL by stripping fragments (e.g. #section)
    static string clean_url(const string& url);
};
