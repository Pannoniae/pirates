#ifndef CORE_STRING_H
#define CORE_STRING_H

#include <locale.h>
#include <stdarg.h>
#include <string.h>
#include <wchar.h>

// What every string block starts with; the characters follow it.
struct string {
    int capacity;
    int length;
};

// The shared empty string: g_emptysStr is its header, and its (empty) characters follow it directly (4cacd0, the
// database's g_emptyStr). One object: the characters are addressed through the header.
extern string g_emptysStr;  // 4cacc8
extern char g_emptyStr;     // 4cacd0: g_emptysStr's characters; prefer BasicString::EmptyChars()

// The game's string: a pointer to the characters, preceded in the same block by a `string` header {capacity,
// length}. The block holds capacity + 1 characters; the characters are always terminated. Every string without a
// block of its own points at g_emptyStr, whose header is g_emptysStr: it is never freed, and narrow and wide
// strings share it.
template <class T>
class BasicString {
public:
    T* m_chars;

    BasicString() : m_chars(EmptyChars()) {}
    BasicString(const T* text);
    BasicString(const BasicString& other);
    BasicString(const T* src, int count);
    ~BasicString() {
        string* header = Header();
        if (header != NULL && header != &g_emptysStr) {
            delete[] reinterpret_cast<char*>(header);
        }
        m_chars = EmptyChars();
    }

    // Inline at most of their callers in the original; String.cpp also instantiates them out of line.
    BasicString& operator=(const BasicString& other) {
        Assign(other.m_chars, other.Length());
        return *this;
    }
    BasicString& operator=(const T* text) {
        if (text != NULL) {
            Assign(text, TextLength(text));
        }
        return *this;
    }
    BasicString& operator+=(const BasicString& other);
    BasicString& operator+=(const T* text);
    bool operator==(const BasicString& other) const;
    bool operator!=(const BasicString& other) const;

    string* Header() const { return reinterpret_cast<string*>(m_chars) - 1; }
    int Length() const { return Header()->length; }
    int Capacity() const { return Header()->capacity; }

    void Reallocate(int capacity);
    void SetLength(int length);
    void Clear();
    // Gives the block back; the string is empty afterwards.
    void Free();

    __forceinline void Assign(const T* src, int count) {
        if (count >= 0 && src != NULL && src != m_chars) {
            if (count != 0) {
                SetLength(count);
                memmove(m_chars, src, count * sizeof(T));
                m_chars[Length()] = 0;
            } else {
                Clear();
            }
        }
    }
    void AssignSub(const T* src, int start, int count);
    __forceinline void Append(const T* src, int count) {
        int length = Length();
        if (count > 0 && length >= 0 && src != NULL) {
            if (length < length + count) {
                SetLength(length + count);
                m_chars[Length()] = 0;
            }
            memmove(m_chars + length, src, count * sizeof(T));
        }
    }
    BasicString& AppendChar(T c) {
        Append(&c, c != 0);
        return *this;
    }

    // The buffer for writing at least minLength characters; ReleaseBuffer then sets the length, by default to the
    // terminated text written.
    T* GetBuffer(int minLength);
    void ReleaseBuffer(int length = -1);

    // A string whose capacity is negative (a locked buffer) is emptied and given its length back.
    void Unlock() {
        int length = Length();
        if (Capacity() < 0) {
            if (length != 0) {
                m_chars[0] = 0;
                Header()->length = 0;
            }
            Header()->length = length;
        }
    }

    int Delete(int index, int count);
    BasicString Mid(int first, int count) const;
    BasicString Left(int count) const;

    // Positions are indexes into the characters, -1 for none. ReverseFind looks before `before` only (the whole
    // string for -1).
    int Find(char c, int start = 0) const {
        if (start < Length() && start >= 0) {
            const char* found = strchr(m_chars + start, c);
            if (found != NULL) {
                return (int)(found - m_chars);
            }
        }
        return -1;
    }
    int Find(const char* text, int start = 0) const {
        if (start < Length() && start >= 0) {
            const char* found = strstr(m_chars + start, text);
            if (found != NULL) {
                return (int)(found - m_chars);
            }
        }
        return -1;
    }
    int FindOneOf(const char* set, int start = 0) const {
        if (start < Length() && start >= 0) {
            const char* found = strpbrk(m_chars + start, set);
            if (found != NULL) {
                return (int)(found - m_chars);
            }
        }
        return -1;
    }
    int ReverseFind(char c, int before = -1) const {
        if (before == -1) {
            before = Length() - 1;
        }
        if (before < Length() && before >= 0) {
            char saved = m_chars[before];
            m_chars[before] = '\0';
            const char* found = strrchr(m_chars, c);
            m_chars[before] = saved;
            if (found != NULL) {
                return (int)(found - m_chars);
            }
        }
        return -1;
    }

    static int TextLength(const char* text) { return (int)strlen(text); }
    static int TextLength(const wchar_t* text) { return (int)wcslen(text); }

    static T* EmptyChars() { return reinterpret_cast<T*>(&g_emptysStr + 1); }

    // Room for length characters and the terminator, in whole 32-byte blocks, less the terminator.
    static int CapacityFor(int length) {
        return (int)(((((unsigned int)length + 1) * sizeof(T) + 31) & ~31u) / sizeof(T)) - 1;
    }
};

typedef BasicString<char> String;
typedef BasicString<wchar_t> WideString;

template <> String::BasicString(const char* src, int count);

String operator+(const char* lhs, const String& rhs);
String operator+(const String& lhs, const char* rhs);
String operator+(const String& lhs, const String& rhs);

// Restores a locale category on destruction (setlocale's own string is overwritten by the next call, so the old
// name is copied).
class LocaleSwitch {
public:
    LocaleSwitch(int category, const char* locale);
    ~LocaleSwitch() {
        setlocale(m_category, m_saved);
        if (m_saved != NULL) {
            delete[] m_saved;
        }
    }

    int m_category;
    char* m_saved;
};

String* string_initFormat(String* s, const char* format, ...);
void string_setWide(String* dest, const wchar_t* src, int start, int count);
String* string_assignWide(String* dest, const wchar_t* src);
String string_tokenize(const String* src, int* pos, char separator);
String string_between(const String* src, int* pos, char open, char close);
String string_getExtension(const String* path);
void string_trimEnd(String* s);
void string_trimEndChar(String* s, char c);
void string_trimEndSet(String* s, const char* set);
void string_trimStart(String* s);
void string_trimStartChar(String* s, char c);
void string_trimStartSet(String* s, const char* set);
int string_removeAll(String* s, const char* text);
int string_insertChar(String* s, int index, char c);
int string_insert(String* s, int index, const char* text);
int string_collapseRuns(String* s, char c);
int string_replaceChar(String* s, char from, char to);
int string_replace(String* s, const char* from, const char* to);
int string_wordWrap(String* s, int width);
int string_countChar(const String* s, char c, int start);
int string_findWord(const String* s, const char* word, int start);
void string_format(String* s, const char* format, ...);
void string_vsformat(String* s, const char* format, va_list args);
void string_unescape(String* s);
int string_parseInt(const String* s, int radix);
void string_shiftUp(String* s);
void string_shiftDown(String* s);

WideString* wstring_assignNarrow(WideString* dest, const char* src);
void wstring_setNarrow(WideString* dest, const char* src, int start, int count);
void wstring_trimEndSet(WideString* s, const wchar_t* set);
void wstring_trimStartSet(WideString* s, const wchar_t* set);
void wstring_format(WideString* s, const wchar_t* format, ...);
void wstring_vsformat(WideString* s, const wchar_t* format, va_list args);

#endif
