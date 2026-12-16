#pragma once
#include <QTabWidget>
#include "Editor.h"

class TabWidget : public QTabWidget {
    Q_OBJECT
public:
    explicit TabWidget(QWidget *parent = nullptr);
    Editor *currentEditor() const;
    Editor *editorAt(int index) const;
    Editor *addEditor(const QString &title = "nuevo");
    int findByPath(const QString &path) const;
};
