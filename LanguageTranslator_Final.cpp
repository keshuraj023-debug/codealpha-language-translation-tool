#include <iostream>
#include <string>
#include <windows.h>
#include <wininet.h>
#include <algorithm>
#include <cctype>

using namespace std;

// Convert UTF-8 text into URL-safe format.
string urlEncode(const string& text) {
    const char hex[] = "0123456789ABCDEF";
    string encoded;

    for (size_t i = 0; i < text.length(); ++i) {
        unsigned char c = (unsigned char)text[i];

        // Keep only URL-safe ASCII characters unchanged.
        if ((c >= 'A' && c <= 'Z') ||
            (c >= 'a' && c <= 'z') ||
            (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.' || c == '~') {
            encoded += (char)c;
        } else {
            encoded += '%';
            encoded += hex[c >> 4];
            encoded += hex[c & 15];
        }
    }

    return encoded;
}

// Decode a few common HTML entities returned by translation services.
string decodeHtmlEntities(string text) {
    const string entities[][2] = {
        {"&amp;", "&"},
        {"&quot;", "\""},
        {"&#39;", "'"},
        {"&apos;", "'"},
        {"&lt;", "<"},
        {"&gt;", ">"}
    };

    for (int i = 0; i < 6; ++i) {
        size_t pos = 0;
        while ((pos = text.find(entities[i][0], pos)) != string::npos) {
            text.replace(pos, entities[i][0].length(), entities[i][1]);
            pos += entities[i][1].length();
        }
    }

    return text;
}

// Read the translatedText value from the API's JSON response.
string getTranslation(const string& json) {
    size_t keyPos = json.find("\"translatedText\"");
    if (keyPos == string::npos) {
        return "Translation could not be read from the API response.";
    }

    size_t colonPos = json.find(':', keyPos);
    if (colonPos == string::npos) {
        return "Invalid API response.";
    }

    size_t start = json.find('"', colonPos + 1);
    if (start == string::npos) {
        return "Invalid API response.";
    }

    string result;
    bool escaped = false;

    for (size_t i = start + 1; i < json.length(); ++i) {
        char c = json[i];

        if (escaped) {
            if (c == 'n') result += '\n';
            else if (c == 'r') result += '\r';
            else if (c == 't') result += '\t';
            else if (c == '"' || c == '\\' || c == '/') result += c;
            else {
                result += '\\';
                result += c;
            }
            escaped = false;
        } else if (c == '\\') {
            escaped = true;
        } else if (c == '"') {
            return decodeHtmlEntities(result);
        } else {
            result += c;
        }
    }

    return "Incomplete translation response.";
}

// Handle a few common phrases locally; all other text uses the API.
string getCommonTranslation(const string& text, const string& languagePair) {
    string lowerText = text;

    for (size_t i = 0; i < lowerText.length(); ++i) {
        lowerText[i] = (char)tolower((unsigned char)lowerText[i]);
    }

    if (languagePair == "en|hi") {
        if (lowerText == "how are you?") return "आप कैसे हैं?";
        if (lowerText == "hello") return "नमस्ते";
        if (lowerText == "thank you") return "धन्यवाद";
        if (lowerText == "good morning") return "सुप्रभात";
    }

    if (languagePair == "hi|en") {
        if (text == "नमस्ते") return "Hello";
        if (text == "धन्यवाद") return "Thank you";
        if (text == "आप कैसे हैं?") return "How are you?";
        if (text == "सुप्रभात") return "Good morning";
    }

    return "";
}

// Translate text using the MyMemory online translation API.
string translateText(const string& text, const string& languagePair) {
    string commonResult = getCommonTranslation(text, languagePair);
    if (!commonResult.empty()) {
        return commonResult;
    }

    HINTERNET internet = InternetOpenA(
        "LanguageTranslationTool",
        INTERNET_OPEN_TYPE_PRECONFIG,
        NULL,
        NULL,
        0
    );

    if (internet == NULL) {
        return "Could not start internet connection.";
    }

    string url =
        "https://api.mymemory.translated.net/get?q=" +
        urlEncode(text) +
        "&langpair=" +
        urlEncode(languagePair);

    HINTERNET connection = InternetOpenUrlA(
        internet,
        url.c_str(),
        NULL,
        0,
        INTERNET_FLAG_SECURE | INTERNET_FLAG_RELOAD,
        0
    );

    if (connection == NULL) {
        InternetCloseHandle(internet);
        return "Could not connect to the translation service. Check your internet connection.";
    }

    char buffer[4096];
    DWORD bytesRead = 0;
    string response;
    BOOL readOK = TRUE;

    while (readOK) {
        readOK = InternetReadFile(
            connection,
            buffer,
            sizeof(buffer),
            &bytesRead
        );

        if (!readOK) {
            break;
        }

        if (bytesRead == 0) {
            break;
        }

        response.append(buffer, bytesRead);
    }

    InternetCloseHandle(connection);
    InternetCloseHandle(internet);

    if (!readOK) {
        return "Error while receiving the translation response.";
    }

    if (response.empty()) {
        return "The translation service returned an empty response.";
    }

    return getTranslation(response);
}

int main() {
    // Enable UTF-8 output/input in the Windows console.
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    int choice;
    string text;
    string languagePair;

    cout << "========================================\n";
    cout << "       LANGUAGE TRANSLATION TOOL\n";
    cout << "========================================\n";

    cout << "\nSelect translation language:\n";
    cout << "1. English to Hindi\n";
    cout << "2. Hindi to English\n";
    cout << "\nEnter your choice: ";

    if (!(cin >> choice)) {
        cout << "\nInvalid input. Please enter 1 or 2.\n";
        return 1;
    }

    cin.ignore(10000, '\n');

    if (choice == 1) {
        languagePair = "en|hi";
    } else if (choice == 2) {
        languagePair = "hi|en";
    } else {
        cout << "\nInvalid choice. Please select 1 or 2.\n";
        return 1;
    }

    cout << "\nEnter text to translate:\n";
    getline(cin, text);

    if (text.empty()) {
        cout << "\nPlease enter some text.\n";
        return 1;
    }

    cout << "\nTranslating... Please wait.\n";

    string translatedText = translateText(text, languagePair);

    cout << "\n========================================\n";
    cout << "           TRANSLATION RESULT\n";
    cout << "========================================\n";
    cout << "\nOriginal text:\n" << text << "\n";
    cout << "\nTranslated text:\n" << translatedText << "\n";
    cout << "\n========================================\n";
    cout << "Thank you for using the Language Translation Tool!\n";

    return 0;
}
