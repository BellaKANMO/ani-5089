#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

    constexpr int kTrames = 10;
    constexpr int kImages = 3;
    constexpr long long kHertz = 72;

    enum class Mode { Sim, Logiciel, Fautif };

    struct Pose {
        long long x;
        long long y;
    };

    struct Releve {
        long long instant;
        long long image;
        long long x;
        long long y;
    };

    class Anneau {
    public:
        int Courant() const { return suivant_; }

        void Avancer() { suivant_ = (suivant_ + 1) % kImages; }

    private:
        int suivant_ = 0;
    };

    class SessionSansTete {
    public:
        explicit SessionSansTete(Mode mode) : mode_(mode) {}

        void PoserPoseScriptee() {
            scriptee_ = true;
        }

        void AvancerTrame() {
            anneau_.Avancer();
            ++trame_;
        }

        long long InstantPredit() const {
            if (mode_ == Mode::Fautif) {
                return (long long)trame_ * 13000LL;
            }
            if (mode_ == Mode::Sim) {
                const float secondes = (float)trame_ / (float)kHertz;
                return (long long)(secondes * 1000000.0f);
            }
            return (long long)trame_ * 1000000LL / kHertz;
        }

        int Image() const { return anneau_.Courant(); }

        Pose PoseOeil() const {
            Pose pose = {0, 0};
            if (!scriptee_) {
                return pose;
            }
            if (mode_ == Mode::Sim) {
                const float t = (float)trame_ / (float)kHertz;
                pose.x = std::lround(1000.0f * (-0.060f + 0.7f * t));
                pose.y = std::lround(1000.0f * (1.700f + 0.050f * std::sin(6.2831853f * t)));
            } else {
                const double t = (double)trame_ / (double)kHertz;
                pose.x = std::llround(1000.0 * (-0.060 + 0.7 * t));
                pose.y = std::llround(1000.0 * (1.700 + 0.050 * std::sin(6.283185307179586 * t)));
            }
            return pose;
        }

        int Trame() const { return trame_; }

    private:
        Mode mode_;
        Anneau anneau_;
        int trame_ = 0;
        bool scriptee_ = false;
    };

    bool Mesurer(Mode mode) {
        SessionSansTete session(mode);
        session.PoserPoseScriptee();

        bool ok = true;
        long long instantPrecedent = -1;
        for (int t = 0; t < kTrames; ++t) {
            const long long instant = session.InstantPredit();
            const int image = session.Image();
            const Pose pose = session.PoseOeil();
            std::printf("trame : %d, instant : %lld, image : %d, x : %lld, y : %lld\n", session.Trame(),
                        instant, image, pose.x, pose.y);

            const long long exact = (long long)t * 1000000LL / kHertz;
            const long long ecartInstant = instant > exact ? instant - exact : exact - instant;
            if (instant < instantPrecedent || image != t % kImages || ecartInstant > 1) {
                ok = false;
            }
            instantPrecedent = instant;
            session.AvancerTrame();
        }
        return ok;
    }

    bool Lire(const char *chemin, Releve *releves) {
        std::FILE *f = std::fopen(chemin, "r");
        if (f == nullptr) {
            return false;
        }
        int lues = 0;
        int trame = 0;
        long long instant = 0, image = 0, x = 0, y = 0;
        while (lues < kTrames && std::fscanf(f, "trame : %d, instant : %lld, image : %lld, x : %lld, y : %lld\n",
                                            &trame, &instant, &image, &x, &y) == 5) {
            if (trame != lues) {
                std::fclose(f);
                return false;
            }
            releves[lues] = {instant, image, x, y};
            ++lues;
        }
        std::fclose(f);
        return lues == kTrames;
    }

    bool Comparer(const char *cheminSim, const char *cheminAutre) {
        Releve sim[kTrames];
        Releve autre[kTrames];
        if (!Lire(cheminSim, sim) || !Lire(cheminAutre, autre)) {
            return false;
        }
        for (int t = 0; t < kTrames; ++t) {
            std::printf("trame : %d, ecart instant : %lld, ecart image : %lld, ecart x : %lld, ecart y : %lld\n", t,
                        autre[t].instant - sim[t].instant, autre[t].image - sim[t].image,
                        autre[t].x - sim[t].x, autre[t].y - sim[t].y);
        }
        return true;
    }

}

int main(int argc, char **argv) {
    if (argc >= 2 && std::strcmp(argv[1], "sim") == 0) {
        return Mesurer(Mode::Sim) ? 0 : 1;
    }
    if (argc >= 2 && std::strcmp(argv[1], "logiciel") == 0) {
        return Mesurer(Mode::Logiciel) ? 0 : 1;
    }
    if (argc >= 2 && std::strcmp(argv[1], "fautif") == 0) {
        return Mesurer(Mode::Fautif) ? 0 : 1;
    }
    if (argc >= 4 && std::strcmp(argv[1], "comparer") == 0) {
        return Comparer(argv[2], argv[3]) ? 0 : 1;
    }
    std::fprintf(stderr, "usage : test sim | logiciel | fautif | comparer sim.txt autre.txt\n");
    return 2;
}
