#ifndef CORE_TEXTFORMAT_H
#define CORE_TEXTFORMAT_H

#include <stdarg.h>

#include <NiTArray.h>

#include "core/String.h"
#include "game/GameTypes.h"

class StringTable;

// ---- The text formatter

// The languages a string table exists for (str_XXX.STR). The game's own numbering.
enum eLanguage {
    LANGUAGE_DUTCH = 4,
    LANGUAGE_ENGLISH_US = 6,  // the language the text is written in: nothing to translate
    LANGUAGE_ENGLISH_UK = 7,
    LANGUAGE_ENGLISH_CANADA = 9,
    LANGUAGE_FRENCH = 13,
    LANGUAGE_GERMAN = 17,
    LANGUAGE_ITALIAN = 23,
    LANGUAGE_PORTUGUESE = 30,
    LANGUAGE_PORTUGUESE_BRAZIL = 31,
    LANGUAGE_SPANISH = 36,
};

// What a token of text.ini takes from the arguments ("Type = __NUM" ...). Kinds below TTK_GENERIC take one
// argument word; the rest take a whole name record (stringp: gender, plural flag, text) by value.
enum eTextTokenKind {
    TTK_NUMBER = 0,          // __NUM: an int
    TTK_STRING = 1,          // __STR: a char*
    TTK_CHAR = 2,            // __CHAR: a char
    TTK_LIST = 3,            // __VAR: an index into the token's Value list
    TTK_GENERIC = 4,         // __GEN: gender and number from the record
    TTK_PERSON = 5,          // __PER: gender from the record, singular
    TTK_MALE = 6,            // __MALE
    TTK_FEMALE = 7,          // __FEMALE
    TTK_NEUTER = 8,          // __NEUTER
    TTK_MALE_PLURAL = 9,     // __MP
    TTK_FEMALE_PLURAL = 10,  // __FP
    TTK_NEUTER_PLURAL = 11,  // __NP
    TTK_SINGULAR = 12,       // __SING: gender from the record
    TTK_PLURAL = 13,         // __PLUR: gender from the record
};

// The gender word of a name record (stringp::gender).
enum eNameGender {
    NG_MALE = 0,
    NG_FEMALE = 1,
    NG_NEUTER = 2,
};

// A token of text.ini: its name with the prefix character left off, and for TTK_LIST its Value strings.
struct TextVariable {
    eTextTokenKind kind;
    String name;
    NiTArray<String>* values;
};

void TextVariable_AddValue(TextVariable* variable, const String* value);
int __cdecl CompareVariableNamesDescending(const void* a, const void* b);

// Composes the game's text from a format with @ tokens and the arguments they take. When a string table is loaded
// for a language other than the one the text is written in, it then translates: the arguments are first left out
// as numbered placeholders (@CITYNAME__FEMALE0, @__NUM1), the text with placeholders is looked up by its hash, and
// the placeholders of the translation are filled in again.
class TextFormatter {
public:
    TextFormatter();

    virtual String GetLanguageCode();
    virtual void OnTextFormatted(String* text) {
    }
    virtual void GetStringTableName(int language, String* name);
    virtual void SelectDefaultLanguage(bool useBlockCache);

    bool LoadTokens(const char* iniPath);
    void SetLanguage(int language, bool useBlockCache);
    bool HasStringTable(int language);
    int FindVariable(const char* text);
    // The language as a file name suffix: "_" and its language code in upper case ("_ENU"). In scene/TownScenery's
    // address range (ce080); not written yet.
    String GetLanguageFileSuffix();
    // Deletes the tokens LoadTokens read.
    void ClearVariables();

    // Format into the text (and the output buffer, when one is set); return the text.
    const char* SetText(const char* format, ...);
    const char* AppendText(const char* format, ...);
    const char* FormatV(const char* format, va_list args, bool append);

    void ExpandTokens(String** in, String** out, va_list args);
    void Translate(String** in, String** out);
    void ResolvePlaceholders(String** in, String** out);

    int m_language;                      // eLanguage
    NiTArray<String*> m_names;           // the name records' texts, by placeholder number
    NiTArray<String*> m_strings;         // the __STR arguments, by placeholder number
    NiTArray<TextVariable*> m_variables; // sorted by name
    NiTArray<int> m_numbers;             // the __NUM and __CHAR arguments, by placeholder number
    String m_format;                     // the two swap roles while formatting
    String m_text;
    StringTable* m_stringTable;
    int m_outputSize;
    char* m_output;                      // when set, the text is also copied here (bounded by m_outputSize)
    char m_tokenPrefix;
};

#endif
