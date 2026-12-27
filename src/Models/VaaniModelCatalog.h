#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

namespace Vaani {

struct ModelOffer {
    QString id;
    QString title;
    QString hint;
    QString whisperFileName;
    QString huggingFacePath;
    qint64 approximateBytes = 0;
    int speedRating = 3;       // 1 (slowest) .. 5 (fastest)
    int accuracyRating = 3;    // 1 .. 5
    QString ramHint;
    QString speedLabel;
    QString bestForLabel;
};

struct ModelRecommendation {
    QString modelId;
    QString reason;
};

QVector<ModelOffer> modelCatalog();
ModelOffer defaultModelOffer();
ModelOffer offerById(const QString& id);
QString formatModelChoiceLabel(const ModelOffer& offer, bool recommended = false);
ModelRecommendation recommendModelForLanguages(const QStringList& languageCodes);

inline QString sileroVadFileName() { return QStringLiteral("ggml-silero-v6.2.0.bin"); }
inline QString sileroHuggingFacePath() {
    return QStringLiteral(
        "https://huggingface.co/ggml-org/whisper-vad/resolve/main/ggml-silero-v6.2.0.bin");
}

inline qint64 sileroVadApproximateBytes() { return 900 * 1024LL; }

} // namespace Vaani
