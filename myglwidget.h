#ifndef MYGLWIDGET_H
#define MYGLWIDGET_H

#include <QPushButton>

#include <QOpenGLWidget>
#include <QOpenGLFunctions>

#include <string>
#include <vector>
#include "Repository/sphererepository.h"
#include "Repository/containerrepository.h"
#include "Repository/contactrepository.h"
#include "contactrenderer.h"

class MyGLWidget : public QOpenGLWidget, public QOpenGLFunctions
{
    Q_OBJECT
public:
    MyGLWidget(QWidget *parent);

    void incrementCurrentfile();
    void decrementCurrentfile();
    void play();
    void stop();
    void reset();
    void setFrameStep(int step);

    // Export
    int frameCount() const;
    const std::vector<int> &loadedFileNumbers() const { return fileNumbers; }
    int displayedFileNumber() const;
    bool exportCurrentImage(const QString &path);
    bool exportVideo(const QString &path, int fps, int first, int last, int step);

    // Contacts (chargés seulement à la demande : fichiers volumineux)
    bool contactsDetected() const { return contactDetection.filesFound > 0; }
    bool contactsLoaded() const { return ctr.isLoaded(); }
    bool contactsLoading() const { return loadingContacts; }
    const ContactRepository::Detection &contactDetectionInfo() const { return contactDetection; }
    std::uint64_t contactsMemory() const { return ctr.memoryBytes(); }
    const ContactDisplaySettings &contactSettings() const { return contactDisplay; }
    void setContactSettings(const ContactDisplaySettings &settings);
    int currentContactCount() const;     // contacts de l'image courante
    double currentReferenceForce() const;
    int lastDrawnContacts() const { return drawnContacts; }

protected:
    void initializeGL() override;
    void paintGL() override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseDoubleClickEvent(QMouseEvent *event) override;
    void wheelEvent(QWheelEvent* event) override;

private:
    int mousePosX, mousePosY;
    bool isMouseDragged;
    bool isDoubleClickMouseDragged;
    SphereRepository sphr {};
    ContainerRepository plr {};
    int currentFile = 0;
    int frameStep = 1;
    bool animation = false;
    bool drawContainer = true;
    bool isLineContainer = false;

    // Numéros des fichiers chargés (fileNumbers[currentFile] = n° de grain_n.txt)
    std::vector<int> fileNumbers {};
    bool loading = false;
    bool exporting = false;

    // Contacts
    QString currentDirectory;
    ContactRepository ctr {};
    ContactRepository::Detection contactDetection {};
    ContactRenderer contactRenderer {};
    ContactDisplaySettings contactDisplay {};
    bool loadingContacts = false;
    int drawnContacts = 0;
    void detectContacts();

    void prepare();
    double posX = 0, posY = 0;
    double zoom;
    double anglex;
    double angley;
    void drawCylinder(double r);
    void run();

signals:
    void updateCurrentfile(int);
    // Détection, chargement ou déchargement des contacts
    void contactsStateChanged();
    // Émis après chaque rendu lorsque des contacts sont chargés (nombre affiché à jour)
    void contactsDrawn();

public slots:
    void loadDirectory(QString directory);
    void on_new_container_visual_parameter(QString directory);
    void loadContacts();
    void unloadContacts();
};

#endif // MYGLWIDGET_H
