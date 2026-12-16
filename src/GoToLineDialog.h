#pragma once
#include <QDialog>
class QSpinBox;
class Editor;

class GoToLineDialog : public QDialog {
    Q_OBJECT
public:
    explicit GoToLineDialog(Editor *editor, QWidget *parent = nullptr);
    void setEditor(Editor *editor);
private slots:
    void go();
private:
    Editor *m_editor;
    QSpinBox *m_spin;
};
