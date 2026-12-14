#pragma once

#include <QString>

class QWidget;

// Message windows in the style of macOS alerts: the application icon, a short
// bold message, an explanation underneath, and buttons named after what they
// do. They slide down from the window as a sheet.
namespace Alerts
{
    enum class SaveChoice { Save, DontSave, Cancel };

    // Returns true when the user picks the action button.
    bool confirm(QWidget *parent, const QString &message, const QString &detail,
                 const QString &action, bool destructive = false);

    SaveChoice askToSave(QWidget *parent, const QString &documentName);

    void warn(QWidget *parent, const QString &message, const QString &detail = QString());
    void about(QWidget *parent, const QString &title, const QString &html);
    void inform(QWidget *parent, const QString &message, const QString &detail = QString());
}
