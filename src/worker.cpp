#include "worker.hpp"

namespace blockheads {

void Worker::Initialize() noexcept {
    initialized_ = true;
}

bool Worker::IsInitialized() const noexcept {
    return initialized_;
}

}  // namespace blockheads
