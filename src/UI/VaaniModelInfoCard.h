#pragma once

#include "Models/VaaniModelCatalog.h"

#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QVBoxLayout>

class VaaniModelInfoCard : public QFrame
{
public:
    explicit VaaniModelInfoCard(QWidget* parent = nullptr)
        : QFrame(parent)
    {
        setObjectName(QStringLiteral("vaaniModelInfoCard"));
        auto* root = new QVBoxLayout(this);
        root->setContentsMargins(12, 10, 12, 10);
        root->setSpacing(8);

        auto* topRow = new QHBoxLayout();
        topRow->setSpacing(8);

        m_recommendBadge = new QLabel(this);
        m_recommendBadge->setObjectName(QStringLiteral("vaaniRecommendBadge"));
        m_recommendBadge->hide();
        topRow->addWidget(m_recommendBadge);

        m_ramLabel = new QLabel(this);
        m_ramLabel->setProperty("class", QVariant(QStringLiteral("vaaniSettingsHint")));
        topRow->addWidget(m_ramLabel);
        topRow->addStretch();
        root->addLayout(topRow);

        auto* barsRow = new QHBoxLayout();
        barsRow->setSpacing(16);

        auto* speedCol = new QVBoxLayout();
        speedCol->setSpacing(4);
        m_speedLabel = new QLabel(this);
        m_speedLabel->setProperty("class", QVariant(QStringLiteral("vaaniSettingsHint")));
        m_speedBar = new QProgressBar(this);
        m_speedBar->setProperty("class", QVariant(QStringLiteral("vaaniRatingBar")));
        m_speedBar->setRange(0, 5);
        m_speedBar->setTextVisible(false);
        speedCol->addWidget(m_speedLabel);
        speedCol->addWidget(m_speedBar);
        barsRow->addLayout(speedCol, 1);

        auto* accCol = new QVBoxLayout();
        accCol->setSpacing(4);
        m_accuracyLabel = new QLabel(this);
        m_accuracyLabel->setProperty("class", QVariant(QStringLiteral("vaaniSettingsHint")));
        m_accuracyBar = new QProgressBar(this);
        m_accuracyBar->setProperty("class", QVariant(QStringLiteral("vaaniRatingBar")));
        m_accuracyBar->setRange(0, 5);
        m_accuracyBar->setTextVisible(false);
        accCol->addWidget(m_accuracyLabel);
        accCol->addWidget(m_accuracyBar);
        barsRow->addLayout(accCol, 1);

        root->addLayout(barsRow);

        m_descriptionLabel = new QLabel(this);
        m_descriptionLabel->setProperty("class", QVariant(QStringLiteral("vaaniSettingsHint")));
        m_descriptionLabel->setWordWrap(true);
        root->addWidget(m_descriptionLabel);
    }

    void updateInfo(const Vaani::ModelOffer& offer,
                    const Vaani::ModelRecommendation& rec)
    {
        const bool isRec = (offer.id == rec.modelId);
        if (isRec) {
            m_recommendBadge->setText(QStringLiteral("Recommended for your languages"));
            m_recommendBadge->show();
        } else {
            m_recommendBadge->hide();
        }

        const double mb = offer.approximateBytes > 0
            ? offer.approximateBytes / (1024.0 * 1024.0) : 0.0;
        m_ramLabel->setText(
            QStringLiteral("Disk: ~%1 MB  •  RAM: %2  •  Best for: %3")
                .arg(QString::number(mb, 'f', 0), offer.ramHint, offer.bestForLabel));

        m_speedLabel->setText(
            QStringLiteral("CPU Speed: %1 (%2/5)").arg(offer.speedLabel).arg(offer.speedRating));
        m_speedBar->setValue(offer.speedRating);

        m_accuracyLabel->setText(
            QStringLiteral("Accuracy: %1/5").arg(offer.accuracyRating));
        m_accuracyBar->setValue(offer.accuracyRating);

        m_descriptionLabel->setText(isRec && !rec.reason.isEmpty() ? rec.reason : offer.hint);
    }

private:
    QLabel* m_recommendBadge = nullptr;
    QLabel* m_ramLabel = nullptr;
    QLabel* m_speedLabel = nullptr;
    QProgressBar* m_speedBar = nullptr;
    QLabel* m_accuracyLabel = nullptr;
    QProgressBar* m_accuracyBar = nullptr;
    QLabel* m_descriptionLabel = nullptr;
};
