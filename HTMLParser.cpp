#include "HTMLParser.hpp"
#include <regex>

using namespace std;

struct URLParts {
    string scheme;
    string host;
    string path;
};

static URLParts parse_url(const string& url) {
    URLParts parts;
    // Basic regex to extract scheme, host, and path
    regex url_regex(R"(^((https?):)?//([^/]+)(/.*)?$)", regex_constants::icase);
    smatch match;
    if (regex_search(url, match, url_regex)) {
        parts.scheme = match[2].matched ? match[2].str() : "http";
        parts.host = match[3].str();
        parts.path = match[4].matched ? match[4].str() : "/";
    }
    return parts;
}

string HTMLParser::clean_url(const string& url) {
    string cleaned = url;
    size_t hash_pos = cleaned.find('#');
    if (hash_pos != string::npos) {
        cleaned = cleaned.substr(0, hash_pos);
    }
    return cleaned;
}

string HTMLParser::resolve_url(const string& baseUrl, const string& relativeUrl) {
    string rel = clean_url(relativeUrl);
    if (rel.empty()) {
        return "";
    }

    // Absolute URLs
    if (rel.rfind("http://", 0) == 0 || rel.rfind("https://", 0) == 0) {
        return rel;
    }

    // Protocol-relative
    if (rel.rfind("//", 0) == 0) {
        URLParts base_parts = parse_url(baseUrl);
        return base_parts.scheme + ":" + rel;
    }

    // Root-relative path
    if (rel.rfind("/", 0) == 0) {
        URLParts base_parts = parse_url(baseUrl);
        if (base_parts.host.empty()) return rel;
        return base_parts.scheme + "://" + base_parts.host + rel;
    }

    // Directory-relative path
    URLParts base_parts = parse_url(baseUrl);
    if (base_parts.host.empty()) return rel;

    string dir = base_parts.path;
    size_t last_slash = dir.find_last_of('/');
    if (last_slash != string::npos) {
        dir = dir.substr(0, last_slash + 1);
    } else {
        dir = "/";
    }

    return base_parts.scheme + "://" + base_parts.host + dir + rel;
}

vector<string> HTMLParser::extract_links(const string& baseUrl, const string& htmlContent) {
    vector<string> links;
    
    // Matches: <a ... href="url" ...> or <a ... href='url' ...>
    regex href_regex(R"(<a\s+[^>]*\bhref\s*=\s*["']([^"']*)["'])", regex_constants::icase);
    
    auto words_begin = sregex_iterator(htmlContent.begin(), htmlContent.end(), href_regex);
    auto words_end = sregex_iterator();

    for (sregex_iterator i = words_begin; i != words_end; ++i) {
        smatch match = *i;
        string rawLink = match[1].str();
        
        // Skip javascript:, mailto:, tel: links
        if (rawLink.rfind("javascript:", 0) == 0 || 
            rawLink.rfind("mailto:", 0) == 0 || 
            rawLink.rfind("tel:", 0) == 0) {
            continue;
        }

        string resolved = resolve_url(baseUrl, rawLink);
        if (!resolved.empty()) {
            links.push_back(resolved);
        }
    }

    return links;
}
