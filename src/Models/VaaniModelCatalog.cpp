#include "Models/VaaniModelCatalog.h"

#include <QSet>

namespace Vaani {

QVector<ModelOffer> modelCatalog()
{
    return {
        { QStringLiteral("tiny-q8"),
          QStringLiteral("Tiny (Q8)"),
          QStringLiteral("Ultra-fast with lowest CPU and RAM use; best for short English phrases."),
          QStringLiteral("ggml-tiny-q8_0.bin"),
          QStringLiteral("https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-tiny-q8_0.bin"),
          45 * 1024 * 1024LL,
          5, 2,
          QStringLiteral("~250 MB RAM"),
          QStringLiteral("Ultra Fast"),
          QStringLiteral("Short English phrases, low-spec CPUs") },

        { QStringLiteral("base-q8"),
          QStringLiteral("Base (Q8)"),
          QStringLiteral("Balanced speed and accuracy for fast everyday English dictation."),
          QStringLiteral("ggml-base-q8_0.bin"),
          QStringLiteral("https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-base-q8_0.bin"),
          150 * 1024 * 1024LL,
          4, 3,
          QStringLiteral("~400 MB RAM"),
          QStringLiteral("Very Fast"),
          QStringLiteral("Everyday English dictation") },

        { QStringLiteral("small-q8"),
          QStringLiteral("Small (Q8)"),
          QStringLiteral("Stronger accent and European language accuracy with moderate CPU load."),
          QStringLiteral("ggml-small-q8_0.bin"),
          QStringLiteral("https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-small-q8_0.bin"),
          260 * 1024 * 1024LL,
          3, 4,
          QStringLiteral("~700 MB RAM"),
          QStringLiteral("Fast"),
          QStringLiteral("English accents & European languages") },

        { QStringLiteral("large-v3-turbo-q5"),
          QStringLiteral("Large-v3 Turbo (Q5)"),
          QStringLiteral("4-layer distilled decoder (~3–5x faster than Medium) with near-Large-v3 accuracy for Hinglish, Hindi, Marathi & English."),
          QStringLiteral("ggml-large-v3-turbo-q5_0.bin"),
          QStringLiteral("https://huggingface.co/ggerganov/whisper.cpp/resolve/main/ggml-large-v3-turbo-q5_0.bin"),
          548 * 1024 * 1024LL,
          3, 5,
          QStringLiteral("~1.6 GB RAM"),
          QStringLiteral("Fast (4-layer decoder)"),
          QStringLiteral("Hinglish, Hindi, Marathi, English & 99+ languages") },

        { QStringLiteral("indic-medium-q8"),
          QStringLiteral("Indic Whisper Medium (Q8)"),
          QStringLiteral("AI4Bharat fine-tune on 10.7k hrs of Indian speech. Highest offline Devanagari accuracy for pure Hindi/Marathi; slower CPU decoding (24 decoder layers)."),
          QStringLiteral("ggml-indic-whisper-medium-q8_0.bin"),
          QStringLiteral("https://huggingface.co/rupind/indic-whisper-medium-gguf/resolve/main/ggml-indic-whisper-medium-q8_0.bin"),
          786 * 1024 * 1024LL,
          2, 5,
          QStringLiteral("~1.8 GB RAM"),
          QStringLiteral("Slower CPU (24-layer decoder)"),
          QStringLiteral("Pure Hindi & Marathi Devanagari accuracy") },
    };
}

ModelOffer defaultModelOffer()
{
    return offerById(QStringLiteral("base-q8"));
}

QString formatModelChoiceLabel(const ModelOffer& offer, bool recommended)
{
    const double mb = offer.approximateBytes > 0 ? offer.approximateBytes / (1024.0 * 1024.0) : 0;
    const QString size =
        mb > 0 ? QStringLiteral("~%1 MB").arg(QString::number(mb, 'f', 0)) : QStringLiteral("—");
    const QString base = QStringLiteral("%1 — %2 (%3)").arg(offer.title, offer.speedLabel, size);
    return recommended ? QStringLiteral("Recommended: %1").arg(base) : base;
}

ModelOffer offerById(const QString& id)
{
    for (const ModelOffer& o : modelCatalog()) {
        if (o.id == id)
            return o;
    }
    return defaultModelOffer();
}

ModelRecommendation recommendModelForLanguages(const QStringList& languageCodes)
{
    static const QSet<QString> kIndicCodes = {
        QStringLiteral("hi"), QStringLiteral("mr"), QStringLiteral("ne"),
        QStringLiteral("bn"), QStringLiteral("gu"), QStringLiteral("pa"),
        QStringLiteral("ta"), QStringLiteral("te"), QStringLiteral("kn"),
        QStringLiteral("ml"), QStringLiteral("as"), QStringLiteral("ur"),
        QStringLiteral("sd")
    };

    bool hasHinglish = false;
    bool hasIndic = false;
    bool hasNonEnglish = false;

    for (const QString& raw : languageCodes) {
        const QString code = raw.trimmed().toLower();
        if (code.isEmpty())
            continue;
        if (code == QLatin1String("hinglish")) {
            hasHinglish = true;
            hasNonEnglish = true;
        } else if (kIndicCodes.contains(code)) {
            hasIndic = true;
            hasNonEnglish = true;
        } else if (code != QLatin1String("en")) {
            hasNonEnglish = true;
        }
    }

    if (hasHinglish) {
        return {
            QStringLiteral("large-v3-turbo-q5"),
            QStringLiteral("Recommended for Hinglish & bilingual speech: fast 4-layer decoder (~3–5x faster than Medium) with strong Hindi/English code-switching accuracy.")
        };
    }

    if (hasIndic) {
        return {
            QStringLiteral("large-v3-turbo-q5"),
            QStringLiteral("Recommended fast high-accuracy model for Hindi & Marathi (~3–5x faster CPU speed). Choose Indic Whisper Medium if you dictate pure Devanagari and prefer max regional accuracy over speed.")
        };
    }

    if (hasNonEnglish) {
        return {
            QStringLiteral("small-q8"),
            QStringLiteral("Recommended for non-English languages and accents with balanced CPU speed (upgrade to Large-v3 Turbo for highest accuracy).")
        };
    }

    return {
        QStringLiteral("base-q8"),
        QStringLiteral("Recommended for fast, lightweight everyday English dictation.")
    };
}

} // namespace Vaani
