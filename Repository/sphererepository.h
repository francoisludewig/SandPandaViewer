#ifndef SPHEREREPOSITORY_H
#define SPHEREREPOSITORY_H

#include "Model/sphere.h"
#include <vector>
#include <string>
#include <functional>

class SphereRepository
{
public:
    SphereRepository();
    void Draw(int n, double radiusScale = 1.0);
    int getN() const {return N;}

    // Nombre de fichiers grain_0.txt, grain_1.txt, ... consécutifs dans <directory>/Out
    static int countFiles(const std::string& directory);

    // Charge les fichiers grain_<n>.txt pour chaque n de fileNumbers.
    // Le premier fichier est lu seul, les suivants en parallèle sur plusieurs threads.
    // onFileLoaded(k) est appelé (un appel à la fois, dans un ordre quelconque) après
    // la lecture du fichier d'indice k dans fileNumbers ; s'il renvoie false, le
    // chargement est interrompu et load renvoie false.
    // Si un fichier est illisible, seuls les fichiers qui le précèdent sont conservés.
    bool load(const std::string& directory,
              const std::vector<int>& fileNumbers,
              const std::function<bool(int)>& onFileLoaded = {});
    // Nombre de sphères et accès à la position / au rayon de la sphère i à l'image n
    int sphereCount() const { return static_cast<int>(spheres.size()); }
    const Sphere &sphere(int i) const { return spheres[i]; }
    double meanRadius(int n) const;

    // numToIndex()[num] = indice de la sphère dont le n° SandPanda (1re colonne de
    // grain_<n>.txt) vaut num ; -1 si aucune. Sert à relier les fichiers de contacts.
    const std::vector<int> &numToIndex() const { return numToIndexTable; }

private:
    std::vector<Sphere> spheres {};
    std::vector<int> numToIndexTable {};
    int N = 0;
};

#endif // SPHEREREPOSITORY_H
