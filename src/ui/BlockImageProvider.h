#pragma once

#include <QImage>
#include <QQuickImageProvider>
#include <QSize>
#include <QString>

namespace KubeDrop {

class BlockImageProvider : public QQuickImageProvider
{
public:
    BlockImageProvider();

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};

} // namespace KubeDrop
