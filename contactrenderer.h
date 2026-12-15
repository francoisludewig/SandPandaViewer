#ifndef CONTACTRENDERER_H
#define CONTACTRENDERER_H

#include <vector>

#include "Repository/contactrepository.h"

class SphereRepository;

// Réglages d'affichage des contacts
struct ContactDisplaySettings
{
    enum class Grains { Normal, Reduced, Hidden };
    enum class Force { Normal, Total };
    enum class Reference { GlobalMean, FrameMean };
    enum class Color { Force, StickSlip, Uniform };

    bool showContacts = true;
    bool showWallContacts = true;
    Grains grains = Grains::Normal;
    Force force = Force::Normal;
    Reference reference = Reference::GlobalMean;
    Color color = Color::Force;
    double scale = 0.5;       // rayon du tube pour F = F_réf, en rayons moyens de grain
    double threshold = 0.0;   // masque les contacts tels que F < threshold * F_réf

    static constexpr double reducedGrainScale = 0.3;
};

// Dessine les contacts d'une image comme des tubes reliant les centres des sphères
// (ou le centre et le point de contact pour une paroi). Section proportionnelle à la force.
class ContactRenderer
{
public:
    ~ContactRenderer();

    // À appeler avec le contexte OpenGL courant (initializeGL)
    void initialize();

    // Force d'un contact selon le réglage (normale ou totale)
    static double force(const ContactRecord &c, const ContactDisplaySettings &settings);

    // Force de référence F_réf utilisée pour la section et la couleur
    static double reference(const std::vector<ContactRecord> &contacts,
                            const ContactRepository &repository,
                            const ContactDisplaySettings &settings);

    // Dessine les contacts de l'image `frame`. Renvoie le nombre de tubes dessinés.
    int draw(const std::vector<ContactRecord> &contacts,
             const SphereRepository &spheres, int frame,
             double referenceForce,
             const ContactDisplaySettings &settings) const;

private:
    unsigned int unitCylinder = 0;   // display list : cylindre de rayon 1, de z = 0 à z = 1

    void drawTube(double x0, double y0, double z0,
                  double x1, double y1, double z1, double radius) const;
};

#endif // CONTACTRENDERER_H
