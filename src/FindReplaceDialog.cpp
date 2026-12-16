#include "FindReplaceDialog.h"
#include "Editor.h"
#include <QLineEdit>
#include <QCheckBox>
#include <QPushButton>
#include <QLabel>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMessageBox>

FindReplaceDialog::FindReplaceDialog(Editor *editor, QWidget *parent)
    : QDialog(parent), m_editor(editor) {
    setWindowTitle("Buscar / Reemplazar");
    setWindowFlag(Qt::Tool);

    m_findEdit = new QLineEdit(this);
    m_replaceEdit = new QLineEdit(this);
    m_caseSensitive = new QCheckBox("Coincidir mayúsculas/minúsculas", this);
    m_wholeWord = new QCheckBox("Palabra completa", this);
    m_wrapAround = new QCheckBox("Envolver", this);
    m_wrapAround->setChecked(true);

    QPushButton *btnFindNext = new QPushButton("Buscar siguiente", this);
    QPushButton *btnFindPrev = new QPushButton("Buscar anterior", this);
    QPushButton *btnCount = new QPushButton("Contar", this);
    QPushButton *btnReplace = new QPushButton("Reemplazar", this);
    QPushButton *btnReplaceAll = new QPushButton("Reemplazar todo", this);
    QPushButton *btnClose = new QPushButton("Cerrar", this);

    QGridLayout *g = new QGridLayout(this);
    g->addWidget(new QLabel("Buscar:"), 0, 0);
    g->addWidget(m_findEdit, 0, 1, 1, 2);
    g->addWidget(new QLabel("Reemplazar:"), 1, 0);
    g->addWidget(m_replaceEdit, 1, 1, 1, 2);

    QVBoxLayout *opts = new QVBoxLayout();
    opts->addWidget(m_caseSensitive);
    opts->addWidget(m_wholeWord);
    opts->addWidget(m_wrapAround);
    g->addLayout(opts, 2, 0, 2, 1);

    QVBoxLayout *btns = new QVBoxLayout();
    btns->addWidget(btnFindNext);
    btns->addWidget(btnFindPrev);
    btns->addWidget(btnCount);
    btns->addWidget(btnReplace);
    btns->addWidget(btnReplaceAll);
    btns->addWidget(btnClose);
    btns->addStretch();
    g->addLayout(btns, 2, 2, 3, 1);

    connect(btnFindNext, &QPushButton::clicked, this, &FindReplaceDialog::findNext);
    connect(btnFindPrev, &QPushButton::clicked, this, &FindReplaceDialog::findPrev);
    connect(btnCount, &QPushButton::clicked, this, &FindReplaceDialog::countOccurrences);
    connect(btnReplace, &QPushButton::clicked, this, &FindReplaceDialog::replaceOne);
    connect(btnReplaceAll, &QPushButton::clicked, this, &FindReplaceDialog::replaceAll);
    connect(btnClose, &QPushButton::clicked, this, &QDialog::close);
    connect(m_findEdit, &QLineEdit::returnPressed, this, &FindReplaceDialog::findNext);
}

void FindReplaceDialog::setEditor(Editor *editor) { m_editor = editor; }
void FindReplaceDialog::setFindMode(bool) { m_findEdit->setFocus(); m_findEdit->selectAll(); }

bool FindReplaceDialog::doFind(bool forward) {
    if (!m_editor) return false;
    QString needle = m_findEdit->text();
    if (needle.isEmpty()) return false;
    bool found = m_editor->findText(needle, forward, m_caseSensitive->isChecked(), m_wholeWord->isChecked(), m_wrapAround->isChecked());
    if (!found) QMessageBox::information(this, "Buscar", "No se encontró: " + needle);
    return found;
}

void FindReplaceDialog::findNext() { doFind(true); }
void FindReplaceDialog::findPrev() { doFind(false); }

void FindReplaceDialog::replaceOne() {
    if (!m_editor) return;
    QString needle = m_findEdit->text();
    if (needle.isEmpty()) return;
    QString sel = m_editor->selectedText();
    Qt::CaseSensitivity cs = m_caseSensitive->isChecked() ? Qt::CaseSensitive : Qt::CaseInsensitive;
    if (sel.compare(needle, cs) == 0) {
        m_editor->replaceSelection(m_replaceEdit->text());
    }
    doFind(true);
}

void FindReplaceDialog::replaceAll() {
    if (!m_editor) return;
    QString needle = m_findEdit->text();
    if (needle.isEmpty()) return;
    int count = 0;
    // start from beginning
    m_editor->gotoLine(1);
    while (m_editor->findText(needle, true, m_caseSensitive->isChecked(), m_wholeWord->isChecked(), false)) {
        m_editor->replaceSelection(m_replaceEdit->text());
        count++;
        if (count > 100000) break;
    }
    QMessageBox::information(this, "Reemplazar", QString("Reemplazos realizados: %1").arg(count));
}

void FindReplaceDialog::countOccurrences() {
    if (!m_editor) return;
    QString needle = m_findEdit->text();
    if (needle.isEmpty()) return;
    int count = m_editor->countMatches(needle, m_caseSensitive->isChecked(), m_wholeWord->isChecked());
    QMessageBox::information(this, "Contar", QString("Coincidencias: %1").arg(count));
}
