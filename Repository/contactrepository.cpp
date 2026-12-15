#include "Repository/contactrepository.h"

#include <algorithm>
#include <atomic>
#include <charconv>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <thread>

namespace fs = std::filesystem;

float ContactRecord::total() const
{
    return std::sqrt(fn * fn + ft * ft);
}

namespace {

constexpr int TEXT_VALUES_PER_LINE = 17;   // type numA numB px py pz delta Stick nx ny nz tx ty tz Fx Fy Fz
constexpr int BINARY_HEADER_SIZE = 16;     // "SPCT", version, nombre, taille d'enregistrement
constexpr int BINARY_RECORD_MIN = 68;      // 4 int32 + 13 float32

fs::path binaryPath(const std::string &directory, int n)
{
    return fs::path(directory) / "Out" / ("contactD_" + std::to_string(n) + ".bin");
}

fs::path textPath(const std::string &directory, int n)
{
    return fs::path(directory) / "Out" / ("contactD_" + std::to_string(n) + ".txt");
}

// Fichier à lire pour le n° n : le binaire s'il existe, sinon le texte ; vide si aucun
fs::path contactPath(const std::string &directory, int n, bool *isBinary = nullptr)
{
    std::error_code ec;
    fs::path p = binaryPath(directory, n);
    if (fs::exists(p, ec)) {
        if (isBinary) *isBinary = true;
        return p;
    }
    p = textPath(directory, n);
    if (fs::exists(p, ec)) {
        if (isBinary) *isBinary = false;
        return p;
    }
    return {};
}

bool readWholeFile(const fs::path &path, std::string &buffer)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open())
        return false;
    file.seekg(0, std::ios::end);
    const std::streamoff size = file.tellg();
    if (size < 0)
        return false;
    buffer.resize(static_cast<size_t>(size));
    file.seekg(0, std::ios::beg);
    file.read(buffer.data(), size);
    return static_cast<bool>(file) || file.gcount() == size;
}

inline bool nextNumber(const char *&p, const char *end, double &value)
{
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
        ++p;
    if (p >= end)
        return false;
    if (*p == '+')
        ++p;
    const auto result = std::from_chars(p, end, value);
    if (result.ec != std::errc())
        return false;
    p = result.ptr;
    return true;
}

// Indice de la sphère de n° num (-1 si inconnue)
inline int32_t sphereIndex(const std::vector<int> &numToIndex, int num)
{
    if (num < 0 || num >= static_cast<int>(numToIndex.size()))
        return -1;
    return numToIndex[num];
}

// Construit un ContactRecord à partir des valeurs exportées par SandPanda.
// Renvoie false pour les contacts non affichés (bodies, sphères absentes, autres types).
bool makeRecord(int type, int numA, int numB, int stick,
                double px, double py, double pz,
                double nx, double ny, double nz,
                double fx, double fy, double fz,
                const std::vector<int> &numToIndex, ContactRecord &rec)
{
    if (type < 0 || type > 4)   // grains et parois uniquement (pas de bodies ni hollow balls)
        return false;
    rec.a = sphereIndex(numToIndex, numA);
    if (rec.a < 0)
        return false;
    if (type == 0) {
        rec.b = sphereIndex(numToIndex, numB);
        if (rec.b < 0)
            return false;
    } else {
        rec.b = numB;   // n° de la paroi
    }
    const double fdotn = fx * nx + fy * ny + fz * nz;
    const double f2 = fx * fx + fy * fy + fz * fz;
    rec.fn = static_cast<float>(std::fabs(fdotn));
    rec.ft = static_cast<float>(std::sqrt(std::max(0.0, f2 - fdotn * fdotn)));
    rec.px = static_cast<float>(px);
    rec.py = static_cast<float>(py);
    rec.pz = static_cast<float>(pz);
    rec.type = static_cast<uint8_t>(type);
    rec.stick = stick ? 1 : 0;
    return true;
}

bool parseBinary(const std::string &buffer, const std::vector<int> &numToIndex,
                 std::vector<ContactRecord> &out, const fs::path &path)
{
    if (buffer.size() < BINARY_HEADER_SIZE || std::memcmp(buffer.data(), "SPCT", 4) != 0) {
        std::cerr << "Contacts : en-tête binaire invalide dans " << path << "\n";
        return false;
    }
    int32_t header[3];
    std::memcpy(header, buffer.data() + 4, sizeof(header));
    const int32_t count = header[1];
    const int32_t recordSize = header[2];
    if (count < 0 || recordSize < BINARY_RECORD_MIN) {
        std::cerr << "Contacts : format binaire non pris en charge dans " << path << "\n";
        return false;
    }
    const size_t available = (buffer.size() - BINARY_HEADER_SIZE) / recordSize;
    const size_t n = std::min<size_t>(count, available);
    if (n < static_cast<size_t>(count))
        std::cerr << "Contacts : fichier tronqué " << path << "\n";

    out.reserve(n);
    const char *p = buffer.data() + BINARY_HEADER_SIZE;
    for (size_t i = 0; i < n; ++i, p += recordSize) {
        int32_t ids[4];
        float v[13];   // px py pz delta nx ny nz tx ty tz Fx Fy Fz
        std::memcpy(ids, p, sizeof(ids));
        std::memcpy(v, p + sizeof(ids), sizeof(v));
        ContactRecord rec;
        if (makeRecord(ids[0], ids[1], ids[2], ids[3], v[0], v[1], v[2],
                       v[4], v[5], v[6], v[10], v[11], v[12], numToIndex, rec))
            out.push_back(rec);
    }
    return true;
}

bool parseText(const std::string &buffer, const std::vector<int> &numToIndex,
               std::vector<ContactRecord> &out, const fs::path &path)
{
    const char *p = buffer.data();
    const char *end = p + buffer.size();
    double countValue = 0;
    if (!nextNumber(p, end, countValue)) {
        std::cerr << "Contacts : nombre de contacts illisible dans " << path << "\n";
        return false;
    }
    out.reserve(static_cast<size_t>(std::max(0.0, countValue)));

    double v[TEXT_VALUES_PER_LINE];
    while (p < end) {
        // passe à la ligne suivante
        while (p < end && *p != '\n')
            ++p;
        if (p < end)
            ++p;
        if (p >= end)
            break;
        const char *lineEnd = static_cast<const char *>(std::memchr(p, '\n', end - p));
        if (!lineEnd)
            lineEnd = end;
        int j = 0;
        const char *q = p;
        while (j < TEXT_VALUES_PER_LINE && nextNumber(q, lineEnd, v[j]))
            ++j;
        if (j == TEXT_VALUES_PER_LINE) {
            ContactRecord rec;
            if (makeRecord(static_cast<int>(v[0]), static_cast<int>(v[1]), static_cast<int>(v[2]),
                           static_cast<int>(v[7]), v[3], v[4], v[5],
                           v[8], v[9], v[10], v[14], v[15], v[16], numToIndex, rec))
                out.push_back(rec);
        }
        p = lineEnd;
    }
    return true;
}

// Nombre de contacts annoncé dans l'en-tête (sans lire tout le fichier)
std::uint64_t headerCount(const fs::path &path, bool binary)
{
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open())
        return 0;
    if (binary) {
        char header[BINARY_HEADER_SIZE];
        if (!file.read(header, sizeof(header)) || std::memcmp(header, "SPCT", 4) != 0)
            return 0;
        int32_t count;
        std::memcpy(&count, header + 8, sizeof(count));
        return count > 0 ? static_cast<std::uint64_t>(count) : 0;
    }
    long long count = 0;
    file >> count;
    return count > 0 ? static_cast<std::uint64_t>(count) : 0;
}

} // namespace

std::uintmax_t ContactRepository::fileSize(const std::string &directory, int n)
{
    const fs::path p = contactPath(directory, n);
    if (p.empty())
        return 0;
    std::error_code ec;
    const auto size = fs::file_size(p, ec);
    return ec ? 0 : size;
}

ContactRepository::Detection ContactRepository::detect(const std::string &directory,
                                                       const std::vector<int> &fileNumbers)
{
    Detection d;
    for (int n : fileNumbers) {
        bool binary = false;
        const fs::path p = contactPath(directory, n, &binary);
        if (p.empty())
            continue;
        std::error_code ec;
        const auto size = fs::file_size(p, ec);
        ++d.filesFound;
        d.diskBytes += ec ? 0 : size;
        d.contactCount += headerCount(p, binary);
        d.anyBinary = d.anyBinary || binary;
    }
    return d;
}

bool ContactRepository::load(const std::string &directory,
                             const std::vector<int> &fileNumbers,
                             const std::vector<int> &numToIndex,
                             const std::function<bool(int)> &onFileLoaded)
{
    clear();
    const int M = static_cast<int>(fileNumbers.size());
    std::vector<std::vector<ContactRecord>> loaded(M);

    // Chaque fichier remplit sa propre case : pas de verrou nécessaire
    auto parseFile = [&](int k) {
        bool binary = false;
        const fs::path path = contactPath(directory, fileNumbers[k], &binary);
        if (path.empty())
            return;   // pas de contacts pour cette image (ex. grain_0)
        std::string buffer;
        if (!readWholeFile(path, buffer)) {
            std::cerr << "Cannot open " << path << "\n";
            return;
        }
        if (binary)
            parseBinary(buffer, numToIndex, loaded[k], path);
        else
            parseText(buffer, numToIndex, loaded[k], path);
    };

    std::atomic<int> nextIndex{0};
    std::atomic<bool> canceled{false};
    std::mutex callbackMutex;
    auto worker = [&]() {
        while (!canceled) {
            const int k = nextIndex.fetch_add(1);
            if (k >= M)
                return;
            parseFile(k);
            if (onFileLoaded) {
                std::lock_guard<std::mutex> lock(callbackMutex);
                if (!onFileLoaded(k))
                    canceled = true;
            }
        }
    };

    const unsigned hw = std::max(1u, std::thread::hardware_concurrency());
    const int threadCount = static_cast<int>(std::min<unsigned>(hw, 8));
    std::vector<std::thread> threads;
    for (int t = 1; t < threadCount; ++t)
        threads.emplace_back(worker);
    worker();
    for (auto &t : threads)
        t.join();

    if (canceled)
        return false;

    // Forces moyennes de référence (contacts de force non nulle)
    double sumFn = 0, sumF = 0;
    std::uint64_t nFn = 0, nF = 0;
    for (const auto &frame : loaded)
        for (const auto &c : frame) {
            if (c.fn > 0) { sumFn += c.fn; ++nFn; }
            const float f = c.total();
            if (f > 0) { sumF += f; ++nF; }
        }
    meanFn = nFn ? sumFn / nFn : 0;
    meanF = nF ? sumF / nF : 0;

    frames = std::move(loaded);
    return true;
}

void ContactRepository::clear()
{
    frames.clear();
    frames.shrink_to_fit();
    meanFn = 0;
    meanF = 0;
}

const std::vector<ContactRecord> &ContactRepository::frame(int k) const
{
    static const std::vector<ContactRecord> empty;
    if (k < 0 || k >= static_cast<int>(frames.size()))
        return empty;
    return frames[k];
}

std::uint64_t ContactRepository::memoryBytes() const
{
    std::uint64_t bytes = 0;
    for (const auto &f : frames)
        bytes += f.capacity() * sizeof(ContactRecord);
    return bytes;
}
