#ifndef CONTACTDIALOG_H
#define CONTACTDIALOG_H

#include <QDialog>

class MyGLWidget;
class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QLabel;
class QPushButton;

// Fenêtre non modale : chargement / déchargement des contacts et réglages d'affichage
class ContactDialog : public QDialog
{
    Q_OBJECT
public:
    explicit ContactDialog(MyGLWidget *glWidget, QWidget *parent = nullptr);

public slots:
    void refresh();   // met à jour les informations et l'état des boutons

private:
    MyGLWidget *gl;
    QLabel *info;
    QPushButton *loadButton;
    QPushButton *unloadButton;
    QCheckBox *showContacts;
    QCheckBox *showWallContacts;
    QComboBox *grains;
    QComboBox *force;
    QComboBox *reference;
    QComboBox *color;
    QDoubleSpinBox *scale;
    QDoubleSpinBox *threshold;

    void applySettings();
};

#endif // CONTACTDIALOG_H
