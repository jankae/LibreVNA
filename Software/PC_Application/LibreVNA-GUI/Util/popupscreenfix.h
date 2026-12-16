#ifndef POPUPSCREENFIX_H
#define POPUPSCREENFIX_H

#include <QObject>
#include <QEvent>
#include <QWidget>
#include <QWindow>
#include <QScreen>
#include <QCursor>
#include <QApplication>
#include <QGuiApplication>

// Workaround for Qt on Windows with multiple monitors: popups (QMenu, QComboBox
// dropdowns, completers, tooltips) are sometimes shown on another monitor than
// the one the application window is on (see e.g. QTBUG-97533, QTBUG-106099,
// QTBUG-129993). The underlying cause is that the native popup window stays
// associated with the screen it was first created on.
//
// Installed as an application-wide event filter, this intercepts the show event
// of every popup (sent before the native window is made visible), determines the
// screen the user is actually working on and moves the popup onto it.
class PopupScreenFix : public QObject
{
public:
    using QObject::QObject;

protected:
    bool eventFilter(QObject *obj, QEvent *event) override
    {
        if(event->type() == QEvent::Show && obj->isWidgetType()) {
            auto w = static_cast<QWidget*>(obj);
            if(w->isWindow()) {
                auto type = w->windowType();
                if(type == Qt::Popup || type == Qt::ToolTip) {
                    fixScreen(w);
                }
            }
        }
        return QObject::eventFilter(obj, event);
    }

private:
    static QScreen *referenceScreen(QWidget *popup)
    {
        // 1. The screen under the mouse cursor, if the cursor is within one of our windows
        //    (a popup is almost always opened by clicking somewhere in the application)
        const QPoint cursor = QCursor::pos();
        auto active = QApplication::activeWindow();
        if(active && active != popup && active->frameGeometry().contains(cursor)) {
            if(auto s = QGuiApplication::screenAt(cursor)) {
                return s;
            }
        }
        // 2. The screen of the widget that owns the popup (e.g. the combobox)
        if(auto parent = popup->parentWidget()) {
            if(auto s = QGuiApplication::screenAt(parent->mapToGlobal(parent->rect().center()))) {
                return s;
            }
        }
        // 3. The screen of the active window
        if(active && active != popup) {
            if(auto s = QGuiApplication::screenAt(active->frameGeometry().center())) {
                return s;
            }
        }
        // 4. Wherever Qt wanted to place the popup
        return QGuiApplication::screenAt(popup->geometry().center());
    }

    static void fixScreen(QWidget *popup)
    {
        auto handle = popup->windowHandle();
        if(!handle) {
            return;
        }
        auto target = referenceScreen(popup);
        if(!target) {
            return;
        }
        QRect geom = popup->geometry();
        const QRect avail = target->availableGeometry();
        if(!avail.contains(geom.center())) {
            // popup was positioned on another screen, move it into the target screen
            if(geom.width() > avail.width()) {
                geom.setWidth(avail.width());
            }
            if(geom.height() > avail.height()) {
                geom.setHeight(avail.height());
            }
            geom.moveLeft(qBound(avail.left(), geom.left(), avail.right() - geom.width() + 1));
            geom.moveTop(qBound(avail.top(), geom.top(), avail.bottom() - geom.height() + 1));
        }
        if(handle->screen() != target) {
            handle->setScreen(target);
        }
        if(popup->geometry() != geom) {
            popup->setGeometry(geom);
        }
    }
};

#endif // POPUPSCREENFIX_H
