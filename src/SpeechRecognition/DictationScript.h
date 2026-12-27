#pragma once

#include <QChar>
#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>
#include "Utils/LanguageUtils.h"

// Which script a dictated language is written in, and what to do when the speech
// model answers in another one.
//
// Session 624 Pass 9 review, SH-2 (Session 625): on the base model Hindi, Marathi
// and Nepali are sometimes written in Arabic (Urdu) script, and the English prompt
// the engine carries from slice to slice kept pulling the next slice the same way.
// For the 26 non-Latin languages the engine now (1) decodes without the rolling
// prompt, (2) gives the three Devanagari languages a one-sentence prompt in their
// own script, (3) retries once with a wider search when the text comes back in the
// wrong script, and (4) removes only the letters that are in a different non-Latin
// script, so Latin words, numbers, punctuation, joiners and line breaks all stay.
// The functions are pure and work on whole code points, so they are exercised
// without a speech model.
namespace DictationScript {

enum class Script {
    Latin, Common, Devanagari, Bengali, Gurmukhi, Gujarati, Tamil, Telugu, Kannada,
    Malayalam, Sinhala, Thai, Lao, Myanmar, Georgian, Ethiopic, Khmer, Hebrew, Arabic,
    Han, Hiragana, Katakana, Hangul, Bopomofo, Other
};

struct Range { char32_t first; char32_t last; Script script; };

// Unicode blocks, sorted by first code point for the lookup below. Everything not
// listed is Common (marks and symbols that belong to no one script) or, for a
// letter, Other (Greek, Cyrillic, and so on).
inline const QVector<Range>& scriptRanges()
{
    static const QVector<Range> r = {
        { 0x0041, 0x024F, Script::Latin },      // Basic Latin letters, Latin-1, Extended A and B
        { 0x0250, 0x02AF, Script::Latin },      // IPA
        { 0x0590, 0x05FF, Script::Hebrew },
        { 0x0600, 0x06FF, Script::Arabic },
        { 0x0750, 0x077F, Script::Arabic },
        { 0x08A0, 0x08FF, Script::Arabic },
        { 0x0900, 0x097F, Script::Devanagari },
        { 0x0980, 0x09FF, Script::Bengali },
        { 0x0A00, 0x0A7F, Script::Gurmukhi },
        { 0x0A80, 0x0AFF, Script::Gujarati },
        { 0x0B80, 0x0BFF, Script::Tamil },
        { 0x0C00, 0x0C7F, Script::Telugu },
        { 0x0C80, 0x0CFF, Script::Kannada },
        { 0x0D00, 0x0D7F, Script::Malayalam },
        { 0x0D80, 0x0DFF, Script::Sinhala },
        { 0x0E00, 0x0E7F, Script::Thai },
        { 0x0E80, 0x0EFF, Script::Lao },
        { 0x1000, 0x109F, Script::Myanmar },
        { 0x10A0, 0x10FF, Script::Georgian },
        { 0x1100, 0x11FF, Script::Hangul },
        { 0x1200, 0x139F, Script::Ethiopic },
        { 0x1780, 0x17FF, Script::Khmer },
        { 0x1E00, 0x1EFF, Script::Latin },      // Latin Extended Additional
        { 0x2C60, 0x2C7F, Script::Latin },
        { 0x2D00, 0x2D2F, Script::Georgian },
        { 0x2D80, 0x2DDF, Script::Ethiopic },
        { 0x3040, 0x309F, Script::Hiragana },
        { 0x30A0, 0x30FF, Script::Katakana },
        { 0x3100, 0x312F, Script::Bopomofo },
        { 0x3130, 0x318F, Script::Hangul },
        { 0x31F0, 0x31FF, Script::Katakana },
        { 0x3400, 0x4DBF, Script::Han },
        { 0x4E00, 0x9FFF, Script::Han },
        { 0xA720, 0xA7FF, Script::Latin },
        { 0xA8E0, 0xA8FF, Script::Devanagari },
        { 0xAC00, 0xD7AF, Script::Hangul },
        { 0xF900, 0xFAFF, Script::Han },
        { 0xFB1D, 0xFB4F, Script::Hebrew },
        { 0xFB50, 0xFDFF, Script::Arabic },
        { 0xFE70, 0xFEFF, Script::Arabic },
        { 0xFF21, 0xFF3A, Script::Latin },      // fullwidth Latin
        { 0xFF41, 0xFF5A, Script::Latin },
        { 0xFF66, 0xFF9F, Script::Katakana },   // halfwidth katakana
        { 0xFFA0, 0xFFDC, Script::Hangul },     // halfwidth hangul
        { 0x20000, 0x2FA1F, Script::Han },      // CJK extensions B to F and compatibility
        { 0x30000, 0x3134F, Script::Han },
    };
    return r;
}

inline bool isMark(QChar::Category c)
{
    return c == QChar::Mark_NonSpacing || c == QChar::Mark_SpacingCombining || c == QChar::Mark_Enclosing;
}

inline bool isLetter(QChar::Category c)
{
    return c == QChar::Letter_Uppercase || c == QChar::Letter_Lowercase || c == QChar::Letter_Titlecase
        || c == QChar::Letter_Modifier || c == QChar::Letter_Other;
}

// The script of one code point. A letter outside every listed block is Other; any
// other character outside them (punctuation, symbols, digits, joiners, combining
// marks of no listed block) is Common.
inline Script scriptOf(char32_t cp)
{
    for (const Range& r : scriptRanges()) {
        if (cp >= r.first && cp <= r.last) {
            // Punctuation, symbols and digits inside a block (the danda, Arabic comma,
            // CJK brackets, digits) belong to no one script.
            const QChar::Category c = QChar::category(cp);
            if (isLetter(c) || isMark(c))
                return r.script;
            return Script::Common;
        }
    }
    return isLetter(QChar::category(cp)) ? Script::Other : Script::Common;
}

// The scripts a language is written in. Empty for a language that is not in the
// 26-language non-Latin set (Latin-script languages are never filtered).
inline QVector<Script> scriptsForLanguage(const QString& code)
{
    static const QHash<QString, QVector<Script>> m = {
        { QStringLiteral("hi"), { Script::Devanagari } },
        { QStringLiteral("mr"), { Script::Devanagari } },
        { QStringLiteral("ne"), { Script::Devanagari } },
        { QStringLiteral("hinglish"), { Script::Devanagari, Script::Latin } },
        { QStringLiteral("ja"), { Script::Han, Script::Hiragana, Script::Katakana } },
        { QStringLiteral("zh"), { Script::Han, Script::Bopomofo } },
        { QStringLiteral("ko"), { Script::Hangul, Script::Han } },
        { QStringLiteral("th"), { Script::Thai } },
        { QStringLiteral("he"), { Script::Hebrew } },
        { QStringLiteral("yi"), { Script::Hebrew } },
        { QStringLiteral("ar"), { Script::Arabic } },
        { QStringLiteral("fa"), { Script::Arabic } },
        { QStringLiteral("ur"), { Script::Arabic } },
        { QStringLiteral("ps"), { Script::Arabic } },
        { QStringLiteral("bn"), { Script::Bengali } },
        { QStringLiteral("gu"), { Script::Gujarati } },
        { QStringLiteral("pa"), { Script::Gurmukhi } },
        { QStringLiteral("ta"), { Script::Tamil } },
        { QStringLiteral("te"), { Script::Telugu } },
        { QStringLiteral("kn"), { Script::Kannada } },
        { QStringLiteral("ml"), { Script::Malayalam } },
        { QStringLiteral("km"), { Script::Khmer } },
        { QStringLiteral("lo"), { Script::Lao } },
        { QStringLiteral("my"), { Script::Myanmar } },
        { QStringLiteral("si"), { Script::Sinhala } },
        { QStringLiteral("ka"), { Script::Georgian } },
        { QStringLiteral("am"), { Script::Ethiopic } },
    };
    return m.value(code.toLower());
}

// A one-sentence prompt in the language's own script. It tells the model which
// script to answer in and nothing else. UTF-8 is what whisper.cpp expects; the text
// is written with \u escapes so no source encoding can change it.
inline QString initialPromptFor(const QString& code)
{
    const QString c = code.toLower();
    if (c == QLatin1String("hi")) return QStringLiteral("\u092F\u0939 \u0939\u093F\u0902\u0926\u0940 \u092E\u0947\u0902 \u0932\u093F\u0916\u093E \u0917\u092F\u093E \u0935\u093E\u0915\u094D\u092F \u0939\u0948\u0964");
    if (c == QLatin1String("mr")) return QStringLiteral("\u0939\u0947 \u092E\u0930\u093E\u0920\u0940\u092E\u0927\u094D\u092F\u0947 \u0932\u093F\u0939\u093F\u0932\u0947\u0932\u0947 \u0935\u093E\u0915\u094D\u092F \u0906\u0939\u0947.");
    if (c == QLatin1String("ne")) return QStringLiteral("\u092F\u094B \u0928\u0947\u092A\u093E\u0932\u0940\u092E\u093E \u0932\u0947\u0916\u093F\u090F\u0915\u094B \u0935\u093E\u0915\u094D\u092F \u0939\u094B\u0964");
    return QString();
}

inline QString initialPromptForHinglish(bool romanized)
{
    Q_UNUSED(romanized);
    // Use a natural mixed Devanagari + English example sentence rather than a
    // meta-instruction so Whisper's "hi" acoustic path decodes spoken Hindi and
    // English loanwords cleanly without echoing instructions.
    return QStringLiteral(
        "\u0915\u0932 office \u092E\u0947\u0902 meeting \u0939\u0948, please check \u0915\u0930 \u0932\u0947\u0928\u093E\u0964");
}

namespace Detail {

inline bool isDevanagariChar(char32_t cp)
{
    return (cp >= 0x0900 && cp <= 0x097F) || (cp >= 0xA8E0 && cp <= 0xA8FF);
}

inline QString transliterateDevanagariWord(const QString& word)
{
    static const QHash<QString, QString> kCommonWords = {
        { QStringLiteral("\u092E\u0948\u0902"), QStringLiteral("main") },
        { QStringLiteral("\u092E\u0947\u0902"), QStringLiteral("mein") },
        { QStringLiteral("\u0939\u0942\u0901"), QStringLiteral("hoon") },
        { QStringLiteral("\u0939\u0948"), QStringLiteral("hai") },
        { QStringLiteral("\u0939\u0948\u0902"), QStringLiteral("hain") },
        { QStringLiteral("\u0925\u093E"), QStringLiteral("tha") },
        { QStringLiteral("\u0925\u0940"), QStringLiteral("thi") },
        { QStringLiteral("\u0925\u0947"), QStringLiteral("the") },
        { QStringLiteral("\u0925\u0940\u0902"), QStringLiteral("theen") },
        { QStringLiteral("\u0928\u0939\u0940\u0902"), QStringLiteral("nahi") },
        { QStringLiteral("\u0928\u0939\u0940"), QStringLiteral("nahi") },
        { QStringLiteral("\u0939\u093E\u0901"), QStringLiteral("haan") },
        { QStringLiteral("\u0939\u093E"), QStringLiteral("haa") },
        { QStringLiteral("\u091C\u0940"), QStringLiteral("ji") },
        { QStringLiteral("\u092F\u0939"), QStringLiteral("yeh") },
        { QStringLiteral("\u092F\u0947"), QStringLiteral("ye") },
        { QStringLiteral("\u0935\u0939"), QStringLiteral("woh") },
        { QStringLiteral("\u0935\u094B"), QStringLiteral("wo") },
        { QStringLiteral("\u0915\u094C\u0928"), QStringLiteral("kaun") },
        { QStringLiteral("\u0915\u094D\u092F\u093E"), QStringLiteral("kya") },
        { QStringLiteral("\u0915\u094D\u092F\u094B\u0902"), QStringLiteral("kyun") },
        { QStringLiteral("\u0915\u094D\u092F\u094B\u0902\u0915\u093F"), QStringLiteral("kyunki") },
        { QStringLiteral("\u0915\u0948\u0938\u0947"), QStringLiteral("kaise") },
        { QStringLiteral("\u0915\u0948\u0938\u093E"), QStringLiteral("kaisa") },
        { QStringLiteral("\u0915\u0939\u093E\u0901"), QStringLiteral("kahan") },
        { QStringLiteral("\u0915\u092C"), QStringLiteral("kab") },
        { QStringLiteral("\u0915\u093F\u0924\u0928\u093E"), QStringLiteral("kitna") },
        { QStringLiteral("\u0914\u0930"), QStringLiteral("aur") },
        { QStringLiteral("\u092F\u093E"), QStringLiteral("ya") },
        { QStringLiteral("\u092A\u0930"), QStringLiteral("par") },
        { QStringLiteral("\u0932\u0947\u0915\u093F\u0928"), QStringLiteral("lekin") },
        { QStringLiteral("\u092E\u0917\u0930"), QStringLiteral("magar") },
        { QStringLiteral("\u092D\u0940"), QStringLiteral("bhi") },
        { QStringLiteral("\u0924\u094B"), QStringLiteral("toh") },
        { QStringLiteral("\u0939\u0940"), QStringLiteral("hi") },
        { QStringLiteral("\u0938\u0947"), QStringLiteral("se") },
        { QStringLiteral("\u0915\u094B"), QStringLiteral("ko") },
        { QStringLiteral("\u0915\u093E"), QStringLiteral("ka") },
        { QStringLiteral("\u0915\u0940"), QStringLiteral("ki") },
        { QStringLiteral("\u0915\u0947"), QStringLiteral("ke") },
        { QStringLiteral("\u0928\u0947"), QStringLiteral("ne") },
        { QStringLiteral("\u0915\u093F"), QStringLiteral("ki") },
        { QStringLiteral("\u0924\u0941\u092E"), QStringLiteral("tum") },
        { QStringLiteral("\u0906\u092A"), QStringLiteral("aap") },
        { QStringLiteral("\u0939\u092E"), QStringLiteral("hum") },
        { QStringLiteral("\u092E\u0941\u091D\u0947"), QStringLiteral("mujhe") },
        { QStringLiteral("\u0924\u0941\u092E\u094D\u0939\u0947\u0902"), QStringLiteral("tumhe") },
        { QStringLiteral("\u0939\u092E\u0947\u0902"), QStringLiteral("humein") },
        { QStringLiteral("\u0909\u0938\u0947"), QStringLiteral("use") },
        { QStringLiteral("\u0909\u0928\u094D\u0939\u0947\u0902"), QStringLiteral("unhe") },
        { QStringLiteral("\u092E\u0947\u0930\u093E"), QStringLiteral("mera") },
        { QStringLiteral("\u092E\u0947\u0930\u0940"), QStringLiteral("meri") },
        { QStringLiteral("\u092E\u0947\u0930\u0947"), QStringLiteral("mere") },
        { QStringLiteral("\u0939\u092E\u093E\u0930\u093E"), QStringLiteral("humara") },
        { QStringLiteral("\u0906\u092A\u0915\u093E"), QStringLiteral("aapka") },
        { QStringLiteral("\u0915\u0930"), QStringLiteral("kar") },
        { QStringLiteral("\u0915\u0930\u0928\u093E"), QStringLiteral("karna") },
        { QStringLiteral("\u0915\u0930\u0928\u0940"), QStringLiteral("karni") },
        { QStringLiteral("\u0915\u0930\u0928\u0947"), QStringLiteral("karne") },
        { QStringLiteral("\u0915\u0930\u0915\u0947"), QStringLiteral("karke") },
        { QStringLiteral("\u0915\u0930\u094B"), QStringLiteral("karo") },
        { QStringLiteral("\u0915\u093F\u092F\u093E"), QStringLiteral("kiya") },
        { QStringLiteral("\u0917\u092F\u093E"), QStringLiteral("gaya") },
        { QStringLiteral("\u0917\u0908"), QStringLiteral("gayi") },
        { QStringLiteral("\u0917\u090F"), QStringLiteral("gaye") },
        { QStringLiteral("\u0930\u0939\u093E"), QStringLiteral("raha") },
        { QStringLiteral("\u0930\u0939\u0940"), QStringLiteral("rahi") },
        { QStringLiteral("\u0930\u0939\u0947"), QStringLiteral("rahe") },
        { QStringLiteral("\u0939\u094B"), QStringLiteral("ho") },
        { QStringLiteral("\u0939\u094B\u0917\u093E"), QStringLiteral("hoga") },
        { QStringLiteral("\u0939\u094B\u0917\u0940"), QStringLiteral("hogi") },
        { QStringLiteral("\u0939\u094B\u0924\u093E"), QStringLiteral("hota") },
        { QStringLiteral("\u092C\u0924\u093E\u0913"), QStringLiteral("batao") },
        { QStringLiteral("\u0920\u0940\u0915"), QStringLiteral("theek") },
        { QStringLiteral("\u0905\u091A\u094D\u091B\u093E"), QStringLiteral("accha") },
        { QStringLiteral("\u092C\u0939\u0941\u0924"), QStringLiteral("bahut") },
        { QStringLiteral("\u091C\u094D\u092F\u093E\u0926\u093E"), QStringLiteral("zyada") },
        { QStringLiteral("\u091C\u093C\u094D\u092F\u093E\u0926\u093E"), QStringLiteral("zyada") },
        { QStringLiteral("\u0905\u092D\u0940"), QStringLiteral("abhi") },
        { QStringLiteral("\u0906\u091C"), QStringLiteral("aaj") },
        { QStringLiteral("\u0915\u0932"), QStringLiteral("kal") },
        { QStringLiteral("\u0938\u0941\u092C\u0939"), QStringLiteral("subah") },
        { QStringLiteral("\u0936\u093E\u092E"), QStringLiteral("shaam") },
        { QStringLiteral("\u0930\u093E\u0924"), QStringLiteral("raat") },
        { QStringLiteral("\u0915\u093E\u092E"), QStringLiteral("kaam") },
        { QStringLiteral("\u0928\u093E\u092E"), QStringLiteral("naam") },
        { QStringLiteral("\u092C\u093E\u0924"), QStringLiteral("baat") },
        { QStringLiteral("\u0932\u094B\u0917"), QStringLiteral("log") },
        { QStringLiteral("\u092D\u093E\u0908"), QStringLiteral("bhai") },
        { QStringLiteral("\u092F\u093E\u0930"), QStringLiteral("yaar") },
        { QStringLiteral("\u0918\u0930"), QStringLiteral("ghar") },
        { QStringLiteral("\u0915\u0941\u091B"), QStringLiteral("kuch") },
        { QStringLiteral("\u0938\u092C"), QStringLiteral("sab") },
        { QStringLiteral("\u0915\u094B\u0908"), QStringLiteral("koi") },
        { QStringLiteral("\u0938\u0939\u0940"), QStringLiteral("sahi") },
        { QStringLiteral("\u0917\u0932\u0924"), QStringLiteral("galat") },
        { QStringLiteral("\u091C\u0930\u0942\u0930\u0940"), QStringLiteral("zaroori") },
        { QStringLiteral("\u091C\u093C\u0930\u0942\u0930\u0940"), QStringLiteral("zaroori") },
    };
    const auto commonIt = kCommonWords.constFind(word);
    if (commonIt != kCommonWords.cend())
        return commonIt.value();

    auto consonantStr = [](char32_t c, bool nukta) -> QString {
        if (nukta) {
            switch (c) {
            case 0x0915: return QStringLiteral("q");
            case 0x0916: return QStringLiteral("kh");
            case 0x0917: return QStringLiteral("gh");
            case 0x091C: return QStringLiteral("z");
            case 0x0921: return QStringLiteral("d");
            case 0x0922: return QStringLiteral("dh");
            case 0x092B: return QStringLiteral("f");
            default: break;
            }
        }
        switch (c) {
        case 0x0915: return QStringLiteral("k");
        case 0x0916: return QStringLiteral("kh");
        case 0x0917: return QStringLiteral("g");
        case 0x0918: return QStringLiteral("gh");
        case 0x0919: return QStringLiteral("ng");
        case 0x091A: return QStringLiteral("ch");
        case 0x091B: return QStringLiteral("chh");
        case 0x091C: return QStringLiteral("j");
        case 0x091D: return QStringLiteral("jh");
        case 0x091E: return QStringLiteral("ny");
        case 0x091F: return QStringLiteral("t");
        case 0x0920: return QStringLiteral("th");
        case 0x0921: return QStringLiteral("d");
        case 0x0922: return QStringLiteral("dh");
        case 0x0923: return QStringLiteral("n");
        case 0x0924: return QStringLiteral("t");
        case 0x0925: return QStringLiteral("th");
        case 0x0926: return QStringLiteral("d");
        case 0x0927: return QStringLiteral("dh");
        case 0x0928: case 0x0929: return QStringLiteral("n");
        case 0x092A: return QStringLiteral("p");
        case 0x092B: return QStringLiteral("ph");
        case 0x092C: return QStringLiteral("b");
        case 0x092D: return QStringLiteral("bh");
        case 0x092E: return QStringLiteral("m");
        case 0x092F: return QStringLiteral("y");
        case 0x0930: case 0x0931: return QStringLiteral("r");
        case 0x0932: case 0x0933: case 0x0934: return QStringLiteral("l");
        case 0x0935: return QStringLiteral("v");
        case 0x0936: case 0x0937: return QStringLiteral("sh");
        case 0x0938: return QStringLiteral("s");
        case 0x0939: return QStringLiteral("h");
        case 0x0958: return QStringLiteral("q");
        case 0x0959: return QStringLiteral("kh");
        case 0x095A: return QStringLiteral("gh");
        case 0x095B: return QStringLiteral("z");
        case 0x095C: return QStringLiteral("d");
        case 0x095D: return QStringLiteral("dh");
        case 0x095E: return QStringLiteral("f");
        case 0x095F: return QStringLiteral("y");
        default: return QString();
        }
    };
    auto isConsonant = [](char32_t c) {
        return (c >= 0x0915 && c <= 0x0939) || (c >= 0x0958 && c <= 0x095F);
    };
    auto matraStr = [](char32_t c, bool wordFinal) -> QString {
        switch (c) {
        case 0x093E: return QStringLiteral("a");
        case 0x093F: return QStringLiteral("i");
        case 0x0940: return wordFinal ? QStringLiteral("i") : QStringLiteral("ee");
        case 0x0941: return QStringLiteral("u");
        case 0x0942: return QStringLiteral("oo");
        case 0x0943: return QStringLiteral("ri");
        case 0x0945: case 0x0946: case 0x0947: return QStringLiteral("e");
        case 0x0948: return QStringLiteral("ai");
        case 0x0949: case 0x094A: case 0x094B: return QStringLiteral("o");
        case 0x094C: return QStringLiteral("au");
        default: return QString();
        }
    };
    auto isMatra = [](char32_t c) {
        return (c >= 0x093E && c <= 0x094C) || c == 0x094E || c == 0x094F;
    };
    auto indepVowelStr = [](char32_t c) -> QString {
        switch (c) {
        case 0x0905: return QStringLiteral("a");
        case 0x0906: return QStringLiteral("aa");
        case 0x0907: return QStringLiteral("i");
        case 0x0908: return QStringLiteral("ee");
        case 0x0909: return QStringLiteral("u");
        case 0x090A: return QStringLiteral("oo");
        case 0x090B: return QStringLiteral("ri");
        case 0x090D: case 0x090E: case 0x090F: return QStringLiteral("e");
        case 0x0910: return QStringLiteral("ai");
        case 0x0911: case 0x0912: case 0x0913: return QStringLiteral("o");
        case 0x0914: return QStringLiteral("au");
        default: return QString();
        }
    };

    const QVector<uint> cps = word.toUcs4();
    const int n = cps.size();
    QString out;
    out.reserve(n * 2);

    int i = 0;
    while (i < n) {
        const char32_t c = cps[i];

        // Punctuation / digits
        if (c == 0x0964 || c == 0x0965) {
            out.append(QLatin1Char('.'));
            ++i;
            continue;
        }
        if (c >= 0x0966 && c <= 0x096F) {
            out.append(QLatin1Char(static_cast<char>('0' + (c - 0x0966))));
            ++i;
            continue;
        }

        const QString iv = indepVowelStr(c);
        if (!iv.isEmpty()) {
            out.append(iv);
            ++i;
            continue;
        }

        if (isConsonant(c)) {
            int idx = i + 1;
            bool nukta = false;
            if (idx < n && cps[idx] == 0x093C) {
                nukta = true;
                ++idx;
            }
            // Common conjunct: क्ष, त्र, ज्ञ
            QString base = consonantStr(c, nukta);
            if (c == 0x091C && idx + 1 < n && cps[idx] == 0x094D && cps[idx + 1] == 0x091E) {
                base = QStringLiteral("gy");
                idx += 2;
            }
            out.append(base);

            if (idx < n && cps[idx] == 0x094D) {
                // Halant suppresses inherent 'a'
                ++idx;
                i = idx;
                continue;
            }
            if (idx < n && isMatra(cps[idx])) {
                const bool matraAtEnd = (idx + 1 >= n)
                    || (idx + 2 == n && (cps[idx + 1] == 0x0902 || cps[idx + 1] == 0x0901));
                out.append(matraStr(cps[idx], matraAtEnd));
                ++idx;
                i = idx;
                continue;
            }

            // Inherent schwa decision (Hindi schwa deletion at word end & open medial syllable)
            const bool atEnd = (idx >= n) || (idx == n - 1 && (cps[idx] == 0x0964 || cps[idx] == 0x0965));
            const bool followedByAnusvara = (idx < n && (cps[idx] == 0x0902 || cps[idx] == 0x0901));
            const bool precededByHalant = (i >= 2 && cps[i - 1] == 0x094D);
            const bool precededByAnusvara = (i >= 2 && (cps[i - 1] == 0x0902 || cps[i - 1] == 0x0901));

            // Medial schwa syncope: e.g. क-र-ना -> karna (drop 'a' if next consonant has a matra and we aren't word-initial or after a cluster)
            bool medialSyncope = false;
            if (!atEnd && !followedByAnusvara && i > 0 && !precededByHalant && !precededByAnusvara && isConsonant(cps[idx])) {
                int afterNext = idx + 1;
                if (afterNext < n && cps[afterNext] == 0x093C)
                    ++afterNext;
                if (afterNext < n && isMatra(cps[afterNext])) {
                    medialSyncope = true;
                }
            }

            if (followedByAnusvara) {
                out.append(QLatin1Char('a'));
            } else if (atEnd) {
                // Keep final 'a' only for single-consonant words (न -> na) or semivowel/liquid clusters (मित्र -> mitra, सत्य -> satya)
                const bool semivowelConjunct = precededByHalant
                    && (c == 0x092F || c == 0x0930 || c == 0x0932 || c == 0x0935);
                if (semivowelConjunct || i == 0)
                    out.append(QLatin1Char('a'));
            } else if (!medialSyncope) {
                out.append(QLatin1Char('a'));
            }
            i = idx;
            continue;
        }

        if (c == 0x0902 || c == 0x0901) {
            // Anusvara / Chandrabindu
            const bool labialNext = (i + 1 < n) && (cps[i + 1] >= 0x092A && cps[i + 1] <= 0x092E);
            out.append(QLatin1Char(labialNext ? 'm' : 'n'));
            ++i;
            continue;
        }
        if (c == 0x0903) {
            out.append(QLatin1Char('h'));
            ++i;
            continue;
        }

        if (QChar::requiresSurrogates(c)) {
            out.append(QChar(QChar::highSurrogate(c)));
            out.append(QChar(QChar::lowSurrogate(c)));
        } else {
            out.append(QChar(static_cast<char16_t>(c)));
        }
        ++i;
    }

    return out;
}

} // namespace Detail

// Transliterates Devanagari segments into natural conversational Hinglish (Latin script)
// while leaving existing English words, numbers, and punctuation untouched.
inline QString transliterateDevanagariToHinglish(const QString& text)
{
    if (text.isEmpty())
        return text;

    bool hasDeva = false;
    const QVector<uint> cps = text.toUcs4();
    for (const uint cp : cps) {
        if (Detail::isDevanagariChar(cp)) {
            hasDeva = true;
            break;
        }
    }
    if (!hasDeva)
        return text;

    QString out;
    out.reserve(text.size() * 2);
    QString devaRun;

    auto flushDeva = [&]() {
        if (!devaRun.isEmpty()) {
            out.append(Detail::transliterateDevanagariWord(devaRun));
            devaRun.clear();
        }
    };

    for (const uint cp : cps) {
        if (Detail::isDevanagariChar(cp)) {
            if (cp == 0x0964 || cp == 0x0965) {
                flushDeva();
                out.append(QLatin1Char('.'));
            } else {
                devaRun.append(QChar(static_cast<char16_t>(cp)));
            }
        } else {
            flushDeva();
            if (QChar::requiresSurrogates(cp)) {
                out.append(QChar(QChar::highSurrogate(cp)));
                out.append(QChar(QChar::lowSurrogate(cp)));
            } else {
                out.append(QChar(static_cast<char16_t>(cp)));
            }
        }
    }
    flushDeva();
    return out;
}

// The non-Latin languages that deliberately get no prompt: their script is not the
// one the base model confuses, so the model alone decides. Every language in
// nonLatinLanguageCodes() has a prompt or is in this list; a test holds that.
inline const QSet<QString>& languagesWithoutPrompt()
{
    static const QSet<QString> s = {
        QStringLiteral("ja"), QStringLiteral("zh"), QStringLiteral("ko"), QStringLiteral("th"),
        QStringLiteral("he"), QStringLiteral("yi"), QStringLiteral("ar"), QStringLiteral("fa"),
        QStringLiteral("ur"), QStringLiteral("ps"), QStringLiteral("bn"), QStringLiteral("gu"),
        QStringLiteral("pa"), QStringLiteral("ta"), QStringLiteral("te"), QStringLiteral("kn"),
        QStringLiteral("ml"), QStringLiteral("km"), QStringLiteral("lo"), QStringLiteral("my"),
        QStringLiteral("si"), QStringLiteral("ka"), QStringLiteral("am"),
    };
    return s;
}

// True for a letter (or a mark that belongs to a script) that is in a non-Latin
// script other than the language's own. Latin letters, digits, punctuation,
// symbols, joiners and whitespace are never wrong.
inline bool isWrongScript(char32_t cp, const QVector<Script>& allowed)
{
    const Script s = scriptOf(cp);
    if (s == Script::Latin || s == Script::Common)
        return false;
    return !allowed.contains(s);
}

inline bool containsWrongScript(const QString& text, const QString& code)
{
    const QVector<Script> allowed = scriptsForLanguage(code);
    if (allowed.isEmpty())
        return false;
    const QVector<uint> cps = text.toUcs4();
    for (const uint cp : cps) {
        if (isLetter(QChar::category(cp)) && isWrongScript(cp, allowed))
            return true;
    }
    return false;
}

// Remove only the letters in a different non-Latin script, and the marks that were
// attached to a letter just removed (they have lost their base). Everything else
// is returned exactly as it came: punctuation, brackets and quotation marks, the
// zero-width joiner and non-joiner Indic spelling needs, digits, symbols, line
// breaks. Works on whole code points, so a character outside the basic plane is not
// split. A space left doubled by a removal is closed up.
inline QString enforce(const QString& text, const QString& code, bool* removedAny = nullptr)
{
    if (removedAny)
        *removedAny = false;
    const QVector<Script> allowed = scriptsForLanguage(code);
    if (allowed.isEmpty() || text.isEmpty())
        return text;

    const QVector<uint> cps = text.toUcs4();
    QString out;
    out.reserve(text.size());
    bool previousRemoved = false;
    bool removed = false;
    for (const uint cp : cps) {
        const QChar::Category cat = QChar::category(cp);
        const bool drop = (isLetter(cat) && isWrongScript(cp, allowed))
                       || (isMark(cat) && previousRemoved && isWrongScript(cp, allowed));
        if (drop) {
            previousRemoved = true;
            removed = true;
            continue;
        }
        // A space that would sit next to a space only because text between them was
        // removed.
        if (previousRemoved && cp == 0x20 && out.endsWith(QLatin1Char(' '))) {
            previousRemoved = false;
            continue;
        }
        previousRemoved = false;
        if (QChar::requiresSurrogates(cp)) {
            out.append(QChar(QChar::highSurrogate(cp)));
            out.append(QChar(QChar::lowSurrogate(cp)));
        } else {
            out.append(QChar(static_cast<char16_t>(cp)));
        }
    }
    if (removedAny)
        *removedAny = removed;
    return removed ? out : text;
}

// True when the text still holds a letter or a number. Used to tell "some wrong
// letters were taken out" from "nothing usable is left".
inline bool hasLetterOrNumber(const QString& text)
{
    const QVector<uint> cps = text.toUcs4();
    for (const uint cp : cps) {
        const QChar::Category c = QChar::category(cp);
        if (isLetter(c) || c == QChar::Number_DecimalDigit || c == QChar::Number_Letter || c == QChar::Number_Other)
            return true;
    }
    return false;
}

} // namespace DictationScript
