#include "TabWidget.h"

TabWidget::TabWidget(QWidget *parent) : QTabWidget(parent) {
    setTabsClosable(true);
    setMovable(true);
    setDocumentMode(true);
}

Editor *TabWidget::currentEditor() const {
    return qobject_cast<Editor*>(currentWidget());
}

Editor *TabWidget::editorAt(int index) const {
    return qobject_cast<Editor*>(widget(index));
}

Editor *TabWidget::addEditor(const QString &title) {
    Editor *e = new Editor(this);
    int idx = addTab(e, title);
    setCurrentIndex(idx);
    return e;
}

int TabWidget::findByPath(const QString &path) const {
    for (int i = 0; i < count(); ++i) {
        Editor *e = editorAt(i);
        if (e && e->filePath() == path) return i;
    }
    return -1;
}
