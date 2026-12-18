#include "GCNModel.h"
#include <cmath>
#include <iomanip>
#include <sstream>

using namespace std;

static double sigmoid(double x) {
    if (x > 20.0) return 1.0;
    if (x < -20.0) return 0.0;
    return 1.0 / (1.0 + exp(-x));
}

GCNModel::GCNModel(int inputFeatures, int hiddenUnits)
    : inputDim(inputFeatures), hiddenDim(hiddenUnits), b2(0.0) {
    W1.assign(inputDim, vector<double>(hiddenDim, 0.0));
    b1.assign(hiddenDim, 0.0);
    W2.assign(hiddenDim, 0.0);

    // Deterministic small initialization so all peers start identically
    for (int i = 0; i < inputDim; i++) {
        for (int h = 0; h < hiddenDim; h++) {
            double val = sin(static_cast<double>((i + 1) * (h + 3))) * 0.1;
            W1[i][h] = val;
        }
    }
    for (int h = 0; h < hiddenDim; h++) {
        W2[h] = cos(static_cast<double>(h + 1)) * 0.1;
    }
}

vector<vector<double>> GCNModel::normalizeAdj(
    const vector<vector<double>>& adj
) {
    int n = static_cast<int>(adj.size());
    vector<vector<double>> aHat(n, vector<double>(n, 0.0));
    vector<double> deg(n, 0.0);

    // A_hat = A + I
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            aHat[i][j] = adj[i][j];
        }
        aHat[i][i] += 1.0;

        for (int j = 0; j < n; j++) {
            deg[i] += aHat[i][j];
        }
    }

    // D^(-1/2) * A_hat * D^(-1/2)
    vector<vector<double>> normA(n, vector<double>(n, 0.0));
    for (int i = 0; i < n; i++) {
        double invSqrtDi = (deg[i] > 0.0) ? (1.0 / sqrt(deg[i])) : 0.0;
        for (int j = 0; j < n; j++) {
            double invSqrtDj = (deg[j] > 0.0) ? (1.0 / sqrt(deg[j])) : 0.0;
            normA[i][j] = aHat[i][j] * invSqrtDi * invSqrtDj;
        }
    }
    return normA;
}

vector<double> GCNModel::predictProbs(
    const vector<vector<double>>& features,
    const vector<vector<double>>& adj
) const {
    int n = static_cast<int>(features.size());
    if (n == 0) return {};

    vector<vector<double>> normA = normalizeAdj(adj);

    // AX = normA * features  (n x inputDim)
    vector<vector<double>> AX(n, vector<double>(inputDim, 0.0));
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < n; k++) {
            if (normA[i][k] == 0.0) continue;
            for (int f = 0; f < inputDim; f++) {
                AX[i][f] += normA[i][k] * features[k][f];
            }
        }
    }

    // H1 = tanh(AX * W1 + b1)  (n x hiddenDim)
    vector<vector<double>> H1(n, vector<double>(hiddenDim, 0.0));
    for (int i = 0; i < n; i++) {
        for (int h = 0; h < hiddenDim; h++) {
            double sum = b1[h];
            for (int f = 0; f < inputDim; f++) {
                sum += AX[i][f] * W1[f][h];
            }
            H1[i][h] = tanh(sum);
        }
    }

    // AH1 = normA * H1  (n x hiddenDim)
    vector<vector<double>> AH1(n, vector<double>(hiddenDim, 0.0));
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < n; k++) {
            if (normA[i][k] == 0.0) continue;
            for (int h = 0; h < hiddenDim; h++) {
                AH1[i][h] += normA[i][k] * H1[k][h];
            }
        }
    }

    // Output probabilities: sigmoid(AH1 * W2 + b2)
    vector<double> probs(n, 0.0);
    for (int i = 0; i < n; i++) {
        double logit = b2;
        for (int h = 0; h < hiddenDim; h++) {
            logit += AH1[i][h] * W2[h];
        }
        probs[i] = sigmoid(logit);
    }

    return probs;
}

double GCNModel::trainLocal(
    const vector<vector<double>>& features,
    const vector<vector<double>>& adj,
    const vector<int>& labels,
    int epochs,
    double lr
) {
    int n = static_cast<int>(features.size());
    if (n == 0 || epochs <= 0) return 0.0;

    vector<vector<double>> normA = normalizeAdj(adj);

    // Precompute AX = normA * features (constant across epochs)
    vector<vector<double>> AX(n, vector<double>(inputDim, 0.0));
    for (int i = 0; i < n; i++) {
        for (int k = 0; k < n; k++) {
            if (normA[i][k] == 0.0) continue;
            for (int f = 0; f < inputDim; f++) {
                AX[i][f] += normA[i][k] * features[k][f];
            }
        }
    }

    double lastLoss = 0.0;

    for (int ep = 0; ep < epochs; ep++) {
        // ---- Forward Pass ----
        vector<vector<double>> H1(n, vector<double>(hiddenDim, 0.0));
        for (int i = 0; i < n; i++) {
            for (int h = 0; h < hiddenDim; h++) {
                double sum = b1[h];
                for (int f = 0; f < inputDim; f++) {
                    sum += AX[i][f] * W1[f][h];
                }
                H1[i][h] = tanh(sum);
            }
        }

        vector<vector<double>> AH1(n, vector<double>(hiddenDim, 0.0));
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < n; k++) {
                if (normA[i][k] == 0.0) continue;
                for (int h = 0; h < hiddenDim; h++) {
                    AH1[i][h] += normA[i][k] * H1[k][h];
                }
            }
        }

        vector<double> probs(n, 0.0);
        double loss = 0.0;
        vector<double> dLogit(n, 0.0);

        for (int i = 0; i < n; i++) {
            double logit = b2;
            for (int h = 0; h < hiddenDim; h++) {
                logit += AH1[i][h] * W2[h];
            }
            double p = sigmoid(logit);
            probs[i] = p;

            double y = static_cast<double>(labels[i]);
            double eps = 1e-7;
            loss += -(y * log(p + eps) + (1.0 - y) * log(1.0 - p + eps));

            // Derivative of BCE + sigmoid w.r.t. logit
            dLogit[i] = (p - y) / static_cast<double>(n);
        }
        lastLoss = loss / static_cast<double>(n);

        // ---- Backward Pass ----
        vector<double> dW2(hiddenDim, 0.0);
        double db2 = 0.0;
        vector<vector<double>> dAH1(n, vector<double>(hiddenDim, 0.0));

        for (int i = 0; i < n; i++) {
            db2 += dLogit[i];
            for (int h = 0; h < hiddenDim; h++) {
                dW2[h] += dLogit[i] * AH1[i][h];
                dAH1[i][h] += dLogit[i] * W2[h];
            }
        }

        // Backprop through normA (symmetric: normA^T == normA)
        vector<vector<double>> dH1(n, vector<double>(hiddenDim, 0.0));
        for (int i = 0; i < n; i++) {
            for (int k = 0; k < n; k++) {
                if (normA[i][k] == 0.0) continue;
                for (int h = 0; h < hiddenDim; h++) {
                    dH1[i][h] += normA[i][k] * dAH1[k][h];
                }
            }
        }

        // Backprop through tanh
        vector<vector<double>> dZ1(n, vector<double>(hiddenDim, 0.0));
        for (int i = 0; i < n; i++) {
            for (int h = 0; h < hiddenDim; h++) {
                double t = H1[i][h];
                dZ1[i][h] = dH1[i][h] * (1.0 - t * t);
            }
        }

        vector<vector<double>> dW1(inputDim, vector<double>(hiddenDim, 0.0));
        vector<double> db1(hiddenDim, 0.0);

        for (int i = 0; i < n; i++) {
            for (int h = 0; h < hiddenDim; h++) {
                db1[h] += dZ1[i][h];
                for (int f = 0; f < inputDim; f++) {
                    dW1[f][h] += AX[i][f] * dZ1[i][h];
                }
            }
        }

        // ---- Gradient Descent Update ----
        for (int f = 0; f < inputDim; f++) {
            for (int h = 0; h < hiddenDim; h++) {
                W1[f][h] -= lr * dW1[f][h];
            }
        }
        for (int h = 0; h < hiddenDim; h++) {
            b1[h] -= lr * db1[h];
            W2[h] -= lr * dW2[h];
        }
        b2 -= lr * db2;
    }

    return lastLoss;
}

double GCNModel::evaluateAccuracy(
    const vector<vector<double>>& features,
    const vector<vector<double>>& adj,
    const vector<int>& labels
) const {
    if (features.empty() || labels.empty()) return 0.0;

    vector<double> probs = predictProbs(features, adj);
    int correct = 0;
    for (size_t i = 0; i < probs.size(); i++) {
        int pred = (probs[i] >= 0.5) ? 1 : 0;
        if (pred == labels[i]) {
            correct++;
        }
    }
    return static_cast<double>(correct) / static_cast<double>(labels.size());
}

vector<double> GCNModel::getFlatWeights() const {
    vector<double> flat;
    flat.reserve(inputDim * hiddenDim + hiddenDim + hiddenDim + 1);

    for (int f = 0; f < inputDim; f++) {
        for (int h = 0; h < hiddenDim; h++) {
            flat.push_back(W1[f][h]);
        }
    }
    for (int h = 0; h < hiddenDim; h++) {
        flat.push_back(b1[h]);
    }
    for (int h = 0; h < hiddenDim; h++) {
        flat.push_back(W2[h]);
    }
    flat.push_back(b2);
    return flat;
}

void GCNModel::setFlatWeights(const vector<double>& flat) {
    size_t idx = 0;
    for (int f = 0; f < inputDim; f++) {
        for (int h = 0; h < hiddenDim; h++) {
            if (idx < flat.size()) W1[f][h] = flat[idx++];
        }
    }
    for (int h = 0; h < hiddenDim; h++) {
        if (idx < flat.size()) b1[h] = flat[idx++];
    }
    for (int h = 0; h < hiddenDim; h++) {
        if (idx < flat.size()) W2[h] = flat[idx++];
    }
    if (idx < flat.size()) b2 = flat[idx++];
}

string GCNModel::serializeWeights() const {
    vector<double> flat = getFlatWeights();
    ostringstream oss;
    oss << fixed << setprecision(5);
    for (size_t i = 0; i < flat.size(); i++) {
        if (i > 0) oss << ",";
        oss << flat[i];
    }
    return oss.str();
}