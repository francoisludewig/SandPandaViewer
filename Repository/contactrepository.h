#ifndef CONTACTREPOSITORY_H
#define CONTACTREPOSITORY_H

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

// Contact compact gardé en mémoire (32 octets) pour l'affichage.
// Lu dans Out/contactD_<n>.bin (option -ocv de SandPanda) ou contactD_<n>.txt (-oc).
struct ContactRecord
{
    int32_t a;        // indice de la sphère A dans SphereRepository
    int32_t b;        // indice de la sphère B (contact grain-grain) ou n° de la paroi
    float px, py, pz; // point de contact
    float fn;         // |F.n| : force normale
    float ft;         // |F - (F.n) n| : force tangentielle
    uint8_t type;     // type SandPanda : 0 grain-grain, 1 plan, 2 plan R, 3 cône, 4 coude
    uint8_t stick;    // 1 si le contact est collé (modèle statique)

    bool isGrainGrain() const { return type == 0; }
    float total() const;   // norme de la force
};

class ContactRepository
{
public:
    // Fichiers de contacts présents pour une sélection de fichiers grain_<n>
    struct Detection
    {
        int filesFound = 0;               // nombre de fichiers trouvés
        std::uintmax_t diskBytes = 0;     // taille totale sur disque
        std::uint64_t contactCount = 0;   // nombre total de contacts (lu dans les en-têtes)
        bool anyBinary = false;           // au moins un fichier binaire
        std::uint64_t memoryBytes() const { return contactCount * sizeof(ContactRecord); }
    };

    // Ne lit que l'en-tête de chaque fichier (rapide).
    static Detection detect(const std::string &directory, const std::vector<int> &fileNumbers);

    // Taille sur disque du fichier de contacts du n° n (0 s'il n'existe pas)
    static std::uintmax_t fileSize(const std::string &directory, int n);

    // Charge les contacts de chaque fichier de la sélection (binaire si présent, sinon texte).
    // numToIndex[num] = indice de la sphère dans SphereRepository (-1 si absente).
    // Les contacts impliquant des bodies ou des sphères absentes sont ignorés.
    // Les fichiers sont lus en parallèle ; onFileLoaded(k) comme pour SphereRepository
    // (renvoie false pour annuler, load renvoie alors false).
    bool load(const std::string &directory,
              const std::vector<int> &fileNumbers,
              const std::vector<int> &numToIndex,
              const std::function<bool(int)> &onFileLoaded = {});

    void clear();
    bool isLoaded() const { return !frames.empty(); }
    int frameCount() const { return static_cast<int>(frames.size()); }
    const std::vector<ContactRecord> &frame(int k) const;
    std::uint64_t memoryBytes() const;

    // Moyennes sur toutes les images chargées (contacts de force non nulle)
    double meanNormalForce() const { return meanFn; }
    double meanTotalForce() const { return meanF; }

private:
    std::vector<std::vector<ContactRecord>> frames;
    double meanFn = 0;
    double meanF = 0;
};

#endif // CONTACTREPOSITORY_H
