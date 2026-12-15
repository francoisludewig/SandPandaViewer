#include "contactdialog.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

#include "myglwidget.h"

namespace {
QString humanSize(std::uint64_t bytes)
{
    const char *units[] = {"o", "Ko", "Mo", "Go", "To"};
    double v = static_cast<double>(bytes);
    int u = 0;
    while (v >= 1024 && u < 4) {
        v /= 1024;
        ++u;
    }
    return QString("%1 %2").arg(v, 0, 'f', u == 0 ? 0 : 1).arg(units[u]);
}
} // namespace

ContactDialog::ContactDialog(MyGLWidget *glWidget, QWidget *parent)
    : QDialog(parent), gl(glWidget)
{
    setWindowTitle(tr("Contacts"));
    setModal(false);

    // --- Données
    info = new QLabel;
    info->setTextFormat(Qt::PlainText);
    loadButton = new QPushButton(tr("Charger les contacts"));
    unloadButton = new QPushButton(tr("Décharger"));
    auto *dataButtons = new QHBoxLayout;
    dataButtons->addWidget(loadButton);
    dataButtons->addWidget(unloadButton);
    auto *dataBox = new QGroupBox(tr("Données"));
    auto *dataLayout = new QVBoxLayout(dataBox);
    dataLayout->addWidget(info);
    dataLayout->addLayout(dataButtons);

    // --- Affichage
    const ContactDisplaySettings s = gl->contactSettings();

    showContacts = new QCheckBox(tr("Afficher les contacts"));
    showContacts->setChecked(s.showContacts);
    showWallContacts = new QCheckBox(tr("Contacts avec les parois"));
    showWallContacts->setChecked(s.showWallContacts);

    grains = new QComboBox;
    grains->addItems({tr("Normaux"), tr("Réduits"), tr("Masqués")});
    grains->setCurrentIndex(static_cast<int>(s.grains));

    force = new QComboBox;
    force->addItems({tr("Normale |F·n|"), tr("Totale |F|")});
    force->setCurrentIndex(static_cast<int>(s.force));

    reference = new QComboBox;
    reference->addItems({tr("Moyenne sur toutes les images"), tr("Moyenne de l'image courante")});
    reference->setCurrentIndex(static_cast<int>(s.reference));
    reference->setToolTip(tr("La moyenne globale garde la même échelle d'une image à l'autre "
                             "(recommandé pour les vidéos)."));

    color = new QComboBox;
    color->addItems({tr("Intensité de la force"), tr("Collé / glissant"), tr("Uniforme")});
    color->setCurrentIndex(static_cast<int>(s.color));

    scale = new QDoubleSpinBox;
    scale->setRange(0.05, 5.0);
    scale->setSingleStep(0.05);
    scale->setDecimals(2);
    scale->setValue(s.scale);
    scale->setToolTip(tr("Rayon du tube pour F = F_réf, en rayons moyens de grain "
                         "(le rayon est plafonné à celui d'un grain)."));

    threshold = new QDoubleSpinBox;
    threshold->setRange(0.0, 10.0);
    threshold->setSingleStep(0.1);
    threshold->setDecimals(2);
    threshold->setValue(s.threshold);
    threshold->setPrefix(tr("F ≥ "));
    threshold->setSuffix(tr(" × F_réf"));
    threshold->setToolTip(tr("Masque les contacts plus faibles (1 = réseau fort uniquement)."));

    auto *displayBox = new QGroupBox(tr("Affichage"));
    auto *form = new QFormLayout(displayBox);
    form->addRow(showContacts);
    form->addRow(showWallContacts);
    form->addRow(tr("Grains :"), grains);
    form->addRow(tr("Force :"), force);
    form->addRow(tr("Référence F_réf :"), reference);
    form->addRow(tr("Section (× rayon) :"), scale);
    form->addRow(tr("Seuil :"), threshold);
    form->addRow(tr("Couleur :"), color);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::hide);

    auto *layout = new QVBoxLayout(this);
    layout->addWidget(dataBox);
    layout->addWidget(displayBox);
    layout->addWidget(buttons);

    // --- Connexions
    connect(loadButton, &QPushButton::clicked, gl, &MyGLWidget::loadContacts);
    connect(unloadButton, &QPushButton::clicked, gl, &MyGLWidget::unloadContacts);
    connect(gl, &MyGLWidget::contactsStateChanged, this, &ContactDialog::refresh);
    connect(gl, &MyGLWidget::contactsDrawn, this, &ContactDialog::refresh);

    for (QCheckBox *box : {showContacts, showWallContacts})
        connect(box, &QCheckBox::toggled, this, &ContactDialog::applySettings);
    for (QComboBox *combo : {grains, force, reference, color})
        connect(combo, &QComboBox::currentIndexChanged, this, &ContactDialog::applySettings);
    for (QDoubleSpinBox *spin : {scale, threshold})
        connect(spin, &QDoubleSpinBox::valueChanged, this, &ContactDialog::applySettings);

    refresh();
}

void ContactDialog::applySettings()
{
    ContactDisplaySettings s;
    s.showContacts = showContacts->isChecked();
    s.showWallContacts = showWallContacts->isChecked();
    s.grains = static_cast<ContactDisplaySettings::Grains>(grains->currentIndex());
    s.force = static_cast<ContactDisplaySettings::Force>(force->currentIndex());
    s.reference = static_cast<ContactDisplaySettings::Reference>(reference->currentIndex());
    s.color = static_cast<ContactDisplaySettings::Color>(color->currentIndex());
    s.scale = scale->value();
    s.threshold = threshold->value();
    gl->setContactSettings(s);
    refresh();
}

void ContactDialog::refresh()
{
    const auto &d = gl->contactDetectionInfo();
    QString text;
    if (!gl->contactsDetected()) {
        text = tr("Aucun fichier de contacts détecté\n(options -oc / -ocv de SandPanda).");
    } else {
        text = tr("Fichiers détectés : %1 (%2 sur disque)\nContacts : %3\n")
                   .arg(d.filesFound)
                   .arg(humanSize(d.diskBytes))
                   .arg(d.contactCount);
        if (gl->contactsLoading()) {
            text += tr("Chargement en cours...");
        } else if (gl->contactsLoaded()) {
            text += tr("Chargés : %1 en mémoire\nImage courante : %2 contacts, %3 affichés\nF_réf = %4 N")
                        .arg(humanSize(gl->contactsMemory()))
                        .arg(gl->currentContactCount())
                        .arg(gl->lastDrawnContacts())
                        .arg(gl->currentReferenceForce(), 0, 'g', 4);
        } else {
            text += tr("Non chargés (mémoire nécessaire : environ %1)")
                        .arg(humanSize(d.memoryBytes()));
        }
    }
    info->setText(text);

    const bool busy = gl->contactsLoading();
    loadButton->setEnabled(gl->contactsDetected() && !gl->contactsLoaded() && !busy);
    unloadButton->setEnabled(gl->contactsLoaded() && !busy);
}
