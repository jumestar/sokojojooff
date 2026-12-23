#include "ai.hpp"
#include <algorithm>
#include <functional>
#include <queue>
#include <tuple>
#include <unordered_map>

AI::AI(const std::vector<std::string>& map,
       const std::vector<sf::Vector2i>& objectifs,
       const std::vector<sf::Vector2i>& boites,
       sf::Vector2i joueur)
    : largeur_(static_cast<int>(map.at(0).size()) + 2) {
    pas_[static_cast<int>(Direction::Up)] = -largeur_;
    pas_[static_cast<int>(Direction::Down)] = largeur_;
    pas_[static_cast<int>(Direction::Left)] = -1;
    pas_[static_cast<int>(Direction::Right)] = 1;

    mur_.assign((map.size() + 2) * largeur_, 1);
    estObjectif_.assign(mur_.size(), 0);
    for (int y = 0; y < static_cast<int>(map.size()); ++y)
        for (int x = 0; x < static_cast<int>(map[y].size()); ++x)
            mur_[indice({x, y})] = map[y][x] == '#';

    for (const auto& o : objectifs) {
        objectifs_.push_back(indice(o));
        estObjectif_[indice(o)] = 1;
    }
    for (const auto& b : boites) boites_.push_back(indice(b));
    joueur_ = indice(joueur);

    calculerDistances();
}

// Pour chaque objectif, parcours en largeur en « tirant » une caisse depuis
// l'objectif. Une case jamais atteinte est une case morte (un coin, par exemple).
void AI::calculerDistances() {
    for (int objectif : objectifs_) {
        std::vector<int> dist(mur_.size(), IMPOSSIBLE);
        std::queue<int> file;
        dist[objectif] = 0;
        file.push(objectif);
        while (!file.empty()) {
            const int c = file.front();
            file.pop();
            for (int d : pas_) {
                const int avant = c - d;
                if (mur_[avant] || mur_[avant - d] || dist[avant] != IMPOSSIBLE) continue;
                dist[avant] = dist[c] + 1;
                file.push(avant);
            }
        }
        distances_.push_back(std::move(dist));
    }
}

// Coût minimal pour affecter chaque caisse à un objectif différent.
// (etat contient les caisses, puis la position du joueur en dernier)
int AI::heuristique(const std::u16string& etat) const {
    const std::size_t n = etat.size() - 1;

    if (n > 12) {  // trop de caisses pour l'affectation exacte : objectif le plus proche
        int total = 0;
        for (std::size_t i = 0; i < n; ++i) {
            int mini = IMPOSSIBLE;
            for (const auto& dist : distances_) mini = std::min(mini, dist[etat[i]]);
            if (mini == IMPOSSIBLE) return IMPOSSIBLE;
            total += mini;
        }
        return total;
    }

    // couts[masque] : coût pour les premières caisses affectées aux objectifs du masque
    static thread_local std::vector<int> couts;
    couts.assign(std::size_t(1) << n, IMPOSSIBLE);
    couts[0] = 0;
    for (std::size_t masque = 0; masque + 1 < couts.size(); ++masque) {
        if (couts[masque] >= IMPOSSIBLE) continue;
        std::size_t caisse = 0;
        for (std::size_t m = masque; m; m &= m - 1) ++caisse;
        for (std::size_t o = 0; o < n; ++o) {
            if (masque & (std::size_t(1) << o)) continue;
            int& cible = couts[masque | (std::size_t(1) << o)];
            cible = std::min(cible, couts[masque] + distances_[o][etat[caisse]]);
        }
    }
    return std::min(couts.back(), static_cast<int>(IMPOSSIBLE));
}

// Un carré 2x2 plein de murs et de caisses ne bougera plus jamais : la partie
// est perdue si une de ses caisses n'est pas sur un objectif.
bool AI::estBloquee(int caisse, const std::vector<char>& occupe) const {
    for (int dx : {-1, 1}) {
        for (int dy : {-largeur_, largeur_}) {
            bool plein = true, horsObjectif = false;
            for (int c : {caisse, caisse + dx, caisse + dy, caisse + dx + dy}) {
                if (!mur_[c] && !occupe[c]) plein = false;
                if (occupe[c] && !estObjectif_[c]) horsObjectif = true;
            }
            if (plein && horsObjectif) return true;
        }
    }
    return false;
}

// Plus court chemin du joueur entre deux cases, sans pousser de caisse
std::vector<Direction> AI::marcher(int depart, int arrivee, const std::vector<char>& occupe) const {
    std::vector<int> venuPar(mur_.size(), -1);
    std::queue<int> file;
    file.push(depart);
    venuPar[depart] = 4;  // marque la case de départ
    while (!file.empty() && venuPar[arrivee] == -1) {
        const int c = file.front();
        file.pop();
        for (int d = 0; d < 4; ++d) {
            const int n = c + pas_[d];
            if (mur_[n] || occupe[n] || venuPar[n] != -1) continue;
            venuPar[n] = d;
            file.push(n);
        }
    }

    std::vector<Direction> chemin;
    for (int c = arrivee; c != depart; c -= pas_[venuPar[c]])
        chemin.push_back(static_cast<Direction>(venuPar[c]));
    std::reverse(chemin.begin(), chemin.end());
    return chemin;
}

std::optional<std::vector<Direction>> AI::resoudre() {
    limiteAtteinte_ = false;
    etatsExplores_ = 0;
    if (boites_.size() != objectifs_.size()) return std::nullopt;

    struct Noeud {
        std::u16string etat;  // caisses triées + case représentant la zone du joueur
        int parent;
        int poussees;
        int caisse;  // case de la caisse avant la poussée
        int dir;
    };

    std::vector<char> occupe(mur_.size(), 0);
    std::vector<char> atteint(mur_.size(), 0);
    std::vector<int> pile;

    // Marque la zone où le joueur peut marcher ; renvoie sa plus petite case, qui
    // sert d'identifiant : deux positions dans la même zone sont équivalentes.
    auto explorerZone = [&](int depart) {
        std::fill(atteint.begin(), atteint.end(), 0);
        pile.assign(1, depart);
        atteint[depart] = 1;
        int mini = depart;
        while (!pile.empty()) {
            const int c = pile.back();
            pile.pop_back();
            mini = std::min(mini, c);
            for (int d : pas_) {
                const int n = c + d;
                if (mur_[n] || occupe[n] || atteint[n]) continue;
                atteint[n] = 1;
                pile.push_back(n);
            }
        }
        return mini;
    };

    std::vector<Noeud> noeuds;
    std::unordered_map<std::u16string, int> meilleur;  // état -> poussées
    using Entree = std::tuple<int, int, int>;          // (score, heuristique, noeud)
    std::priority_queue<Entree, std::vector<Entree>, std::greater<>> ouverts;

    std::u16string initial;
    for (int b : boites_) {
        initial.push_back(static_cast<char16_t>(b));
        occupe[b] = 1;
    }
    std::sort(initial.begin(), initial.end());
    initial.push_back(static_cast<char16_t>(explorerZone(joueur_)));
    for (int b : boites_) occupe[b] = 0;

    const int h0 = heuristique(initial);
    if (h0 >= IMPOSSIBLE) return std::nullopt;
    noeuds.push_back({initial, -1, 0, 0, 0});
    meilleur[initial] = 0;
    ouverts.push({POIDS * h0, h0, 0});

    int final = -1;
    while (!ouverts.empty()) {
        const auto [score, h, id] = ouverts.top();
        ouverts.pop();
        const std::u16string etat = noeuds[id].etat;
        const int poussees = noeuds[id].poussees;
        if (meilleur[etat] < poussees) continue;  // un meilleur chemin existe déjà
        ++etatsExplores_;

        if (h == 0) {  // toutes les caisses sont sur un objectif
            final = id;
            break;
        }
        if (noeuds.size() > MAX_ETATS) {
            limiteAtteinte_ = true;
            break;
        }

        const std::size_t n = etat.size() - 1;
        for (std::size_t i = 0; i < n; ++i) occupe[etat[i]] = 1;
        explorerZone(etat[n]);
        const std::vector<char> zone = atteint;

        for (std::size_t i = 0; i < n; ++i) {
            const int caisse = etat[i];
            for (int d = 0; d < 4; ++d) {
                const int cible = caisse + pas_[d];
                if (!zone[caisse - pas_[d]] || mur_[cible] || occupe[cible]) continue;

                occupe[caisse] = 0;
                occupe[cible] = 1;
                if (!estBloquee(cible, occupe)) {
                    std::u16string suivant = etat;
                    suivant[i] = static_cast<char16_t>(cible);
                    std::sort(suivant.begin(), suivant.end() - 1);
                    const int hSuivant = heuristique(suivant);
                    if (hSuivant < IMPOSSIBLE) {
                        suivant[n] = static_cast<char16_t>(explorerZone(caisse));
                        const auto connu = meilleur.find(suivant);
                        if (connu == meilleur.end() || poussees + 1 < connu->second) {
                            meilleur[suivant] = poussees + 1;
                            noeuds.push_back({suivant, id, poussees + 1, caisse, d});
                            ouverts.push({poussees + 1 + POIDS * hSuivant, hSuivant, static_cast<int>(noeuds.size()) - 1});
                        }
                    }
                }
                occupe[caisse] = 1;
                occupe[cible] = 0;
            }
        }
        for (std::size_t i = 0; i < n; ++i) occupe[etat[i]] = 0;
    }

    if (final == -1) return std::nullopt;

    // Remonte la suite de poussées, puis ajoute la marche entre chacune d'elles
    std::vector<int> suite;
    for (int id = final; noeuds[id].parent != -1; id = noeuds[id].parent) suite.push_back(id);
    std::reverse(suite.begin(), suite.end());

    std::vector<Direction> solution;
    for (int b : boites_) occupe[b] = 1;
    int joueur = joueur_;
    for (int id : suite) {
        const int caisse = noeuds[id].caisse;
        const int d = noeuds[id].dir;
        const std::vector<Direction> marche = marcher(joueur, caisse - pas_[d], occupe);
        solution.insert(solution.end(), marche.begin(), marche.end());
        solution.push_back(static_cast<Direction>(d));
        occupe[caisse] = 0;
        occupe[caisse + pas_[d]] = 1;
        joueur = caisse;
    }
    return solution;
}
