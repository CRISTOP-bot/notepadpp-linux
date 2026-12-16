#include "GoToLineDialog.h"
#include "Editor.h"
#include <QSpinBox>
#include <QPushButton>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>

GoToLineDialog::GoToLineDialog(Editor *editor, QWidget *parent)
    : QDialog(parent), m_editor(editor) {
    setWindowTitle("Ir a línea");
    setWindowFlag(Qt::Tool);
    m_spin = new QSpinBox(this);
    m_spin->setMinimum(1);
    m_spin->setMaximum(99999999);
    QPushButton *goBtn = new QPushButton("Ir", this);
    QPushButton *closeBtn = new QPushButton("Cerrar", this);
    QVBoxLayout *v = new QVBoxLayout(this);
    QHBoxLayout *h = new QHBoxLayout();
    h->addWidget(new QLabel("Línea:"));
    h->addWidget(m_spin);
    v->addLayout(h);
    QHBoxLayout *b = new QHBoxLayout();
    b->addWidget(goBtn);
    b->addWidget(closeBtn);
    v->addLayout(b);
    connect(goBtn, &QPushButton::clicked, this, &GoToLineDialog::go);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::close);
    connect(m_spin, &QSpinBox::editingFinished, this, &GoToLineDialog::go);
}

void GoToLineDialog::setEditor(Editor *editor) {
    m_editor = editor;
    if (m_editor) m_spin->setMaximum(qMax(1, m_editor->lineCount()));
}

void GoToLineDialog::go() {
    if (!m_editor) return;
    m_editor->gotoLine(m_spin->value());
}
