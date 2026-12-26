// Print for QML (`PrintJob`): the document as pages for the paper chosen in the desktop's print
// window (portalprint.h), laid out the way Export as PDF lays it out.
#pragma once

#include "portalprint.h"

#include <QObject>
#include <QString>
#include <QtQml/qqmlregistration.h>

namespace uqword {

/// The PDF of `text` for `choice`: `kind` is "plain", "markdown" or "rich" (HTML), as for
/// App::exportDocument. Only the pages asked for are in it; each has "title · page / pages"
/// at its foot. Returns the file's path, or "" and `error`.
QString textPdf(const QString &text, const QString &kind, const QString &title, const uqprint::Choice &choice,
                const QString &outPath, QString *error);

class PrintJob : public QObject {
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)

public:
    explicit PrintJob(QObject *parent = nullptr);
    bool busy() const { return m_portal.busy(); }

    /// Opens the print window for a document. False while another print is being set up.
    Q_INVOKABLE bool print(const QString &text, const QString &kind, const QString &title);

signals:
    void busyChanged();
    /// "" = sent to the printer, "cancelled", else why not.
    void done(const QString &error);

private:
    PortalPrint m_portal;
};

} // namespace uqword
