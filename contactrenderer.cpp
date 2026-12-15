#include "contactrenderer.h"

#include <QOpenGLFunctions>
#include </usr/include/GL/glu.h>

#include <algorithm>
#include <cmath>

#include "Repository/sphererepository.h"

ContactRenderer::~ContactRenderer()
{
    // La display list appartient au contexte OpenGL du widget, détruit avec lui
}

void ContactRenderer::initialize()
{
    if (unitCylinder != 0)
        return;
    unitCylinder = glGenLists(1);
    GLUquadric *quad = gluNewQuadric();
    gluQuadricNormals(quad, GLU_SMOOTH);
    gluQuadricOrientation(quad, GLU_OUTSIDE);
    glNewList(unitCylinder, GL_COMPILE);
    gluCylinder(quad, 1.0, 1.0, 1.0, 12, 1);
    glEndList();
    gluDeleteQuadric(quad);
}

double ContactRenderer::force(const ContactRecord &c, const ContactDisplaySettings &settings)
{
    return settings.force == ContactDisplaySettings::Force::Normal ? c.fn : c.total();
}

double ContactRenderer::reference(const std::vector<ContactRecord> &contacts,
                                  const ContactRepository &repository,
                                  const ContactDisplaySettings &settings)
{
    if (settings.reference == ContactDisplaySettings::Reference::GlobalMean)
        return settings.force == ContactDisplaySettings::Force::Normal
                   ? repository.meanNormalForce()
                   : repository.meanTotalForce();

    // Moyenne de l'image courante (contacts de force non nulle)
    double sum = 0;
    int n = 0;
    for (const auto &c : contacts) {
        const double f = force(c, settings);
        if (f > 0) {
            sum += f;
            ++n;
        }
    }
    return n ? sum / n : 0;
}

namespace {

// Palette "chaude" : jaune pâle (faible) -> rouge -> rouge sombre (fort),
// bien distincte des grains bleus. t dans [0, 1].
void forceColor(double t)
{
    t = std::clamp(t, 0.0, 1.0);
    double r, g, b;
    if (t < 0.5) {
        const double u = t / 0.5;          // jaune pâle -> rouge
        r = 1.0;
        g = 0.9 * (1 - u) + 0.1 * u;
        b = 0.4 * (1 - u);
    } else {
        const double u = (t - 0.5) / 0.5;  // rouge -> rouge sombre
        r = 1.0 * (1 - u) + 0.45 * u;
        g = 0.1 * (1 - u);
        b = 0.0;
    }
    glColor3d(r, g, b);
}

} // namespace

void ContactRenderer::drawTube(double x0, double y0, double z0,
                               double x1, double y1, double z1, double radius) const
{
    // Coordonnées de la simulation (x, y, z) -> repère OpenGL du viewer (y, z, -x)
    const double sx = y0, sy = z0, sz = -x0;
    const double dx = y1 - y0, dy = z1 - z0, dz = -(x1 - x0);
    const double length = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (length < 1e-12)
        return;

    // Rotation qui amène l'axe z sur la direction du tube
    const double ux = dx / length, uy = dy / length, uz = dz / length;
    double angle = std::acos(std::clamp(uz, -1.0, 1.0)) * 180.0 / M_PI;
    double ax = -uy, ay = ux;   // z x u
    if (std::fabs(ax) < 1e-12 && std::fabs(ay) < 1e-12) {
        ax = 1.0;               // tube parallèle à z : rotation de 0 ou 180° autour de x
        ay = 0.0;
    }

    glPushMatrix();
    glTranslated(sx, sy, sz);
    glRotated(angle, ax, ay, 0.0);
    glScaled(radius, radius, length);
    glCallList(unitCylinder);
    glPopMatrix();
}

int ContactRenderer::draw(const std::vector<ContactRecord> &contacts,
                          const SphereRepository &spheres, int frame,
                          double referenceForce,
                          const ContactDisplaySettings &settings) const
{
    if (unitCylinder == 0 || referenceForce <= 0 || contacts.empty())
        return 0;

    const double meanRadius = spheres.meanRadius(frame);
    if (meanRadius <= 0)
        return 0;
    const double maxRadius = meanRadius;   // un tube ne dépasse pas le rayon d'un grain
    const int sphereCount = spheres.sphereCount();

    if (settings.color == ContactDisplaySettings::Color::Uniform)
        glColor3d(0.75, 0.05, 0.05);

    int drawn = 0;
    for (const auto &c : contacts) {
        if (!c.isGrainGrain() && !settings.showWallContacts)
            continue;
        const double f = force(c, settings);
        if (f <= 0 || f < settings.threshold * referenceForce)
            continue;
        if (c.a < 0 || c.a >= sphereCount)
            continue;

        const Sphere &sa = spheres.sphere(c.a);
        const double xa = sa.X(frame), ya = sa.Y(frame), za = sa.Z(frame);
        double xb, yb, zb;
        if (c.isGrainGrain()) {
            if (c.b < 0 || c.b >= sphereCount)
                continue;
            const Sphere &sb = spheres.sphere(c.b);
            xb = sb.X(frame);
            yb = sb.Y(frame);
            zb = sb.Z(frame);
            // Contact périodique (centres aux deux bords de la boîte) : ignoré pour l'instant
            const double d2 = (xb - xa) * (xb - xa) + (yb - ya) * (yb - ya) + (zb - za) * (zb - za);
            const double reach = 1.5 * (sa.R(frame) + sb.R(frame));
            if (d2 > reach * reach)
                continue;
        } else {
            xb = c.px;   // contact avec une paroi : du centre au point de contact
            yb = c.py;
            zb = c.pz;
        }

        switch (settings.color) {
        case ContactDisplaySettings::Color::Force:
            forceColor(0.5 * f / referenceForce);   // F_réf au milieu de la palette
            break;
        case ContactDisplaySettings::Color::StickSlip:
            if (c.stick)
                glColor3d(0.35, 0.35, 0.35);   // collé : gris
            else
                glColor3d(1.0, 0.5, 0.0);      // glissant : orange
            break;
        case ContactDisplaySettings::Color::Uniform:
            break;
        }

        const double radius = std::min(maxRadius, settings.scale * meanRadius * f / referenceForce);
        drawTube(xa, ya, za, xb, yb, zb, radius);
        ++drawn;
    }
    return drawn;
}
