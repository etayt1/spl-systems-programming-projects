#include "MixingEngineService.h"
#include <iostream>
#include <memory>


/**
 * TODO: Implement MixingEngineService constructor
 */
MixingEngineService::MixingEngineService()
    : decks(), active_deck(0), auto_sync(false), bpm_tolerance(0)
{
    decks[0] = nullptr; 
    decks[1] = nullptr;

    std::cout << "[MixingEngineService] Initialized with 2 empty decks." << std::endl;
    
}

/**
 * TODO: Implement MixingEngineService destructor
 */
MixingEngineService::~MixingEngineService() {
    std::cout << "[MixingEngineService] Cleaning up decks..." << std::endl;

    for (int i = 0; i < 2; i++) {
        if (decks[i] != nullptr) { 
            delete decks[i];
            decks[i] = nullptr; 
        }
    }
}


/**
 * TODO: Implement loadTrackToDeck method
 * @param track: Reference to the track to be loaded
 * @return: Index of the deck where track was loaded, or -1 on failure
 */
int MixingEngineService::loadTrackToDeck(const AudioTrack& track) {
    std::cout << "\n=== Loading Track to Deck ===\n";

    // (b) Clone track polymorphically and wrap in PointerWrapper
    PointerWrapper<AudioTrack> cloned_wrapper = track.clone();

    // (c) Check if clone succeeded
    if (!cloned_wrapper || cloned_wrapper.get() == nullptr) {
        std::cout << "[ERROR] Track: \"" << track.get_title() << "\" failed to clone\n";
        return -1;
    }

    // (d) Identify target deck (the one that is NOT currently active)
    int target;
    bool is_first_track = (decks[0] == nullptr && decks[1] == nullptr);

    if (is_first_track) {
        target = 0;
    } else {
        target = 1 - active_deck;
    }
    
    std::cout << "[Deck Switch] Target deck: " << target << "\n";

    // (f) Unload target deck if occupied
    if (decks[target] != nullptr) {
        delete decks[target];
        decks[target] = nullptr;
    }

    // (g) Perform track preparation on cloned track
    cloned_wrapper->load();
    cloned_wrapper->analyze_beatgrid();
    
    // (h) BPM Management
    if (auto_sync) {
        if (decks[active_deck] == nullptr) {
                sync_bpm(cloned_wrapper);
        }
        else if (!can_mix_tracks(cloned_wrapper)){
            sync_bpm(cloned_wrapper);
        }
        
    }

    // (i) Release pointer from PointerWrapper and assign to deck
    decks[target] = cloned_wrapper.release();
    std::cout << "[Load Complete] '" << decks[target]->get_title() 
              << "' is now loaded on deck " << target << "\n";
    
    // (j) Instant Transition: Immediately unload the previously active deck
    // if (!is_first_track && decks[active_deck] != nullptr && active_deck != target) {
    //     std::cout << "[Unload] Unloading previous deck " << active_deck 
    //               << " (" << decks[active_deck]->get_title() << ")\n";
    //     delete decks[active_deck];
    //     decks[active_deck] = nullptr;
    // }
    
    // (k) Switch active deck
    active_deck = target;
    
    // (l) Log active deck switch
    std::cout << "[Active Deck] Switched to deck " << active_deck << "\n";
    
    // (m) Return target deck index

    displayDeckStatus();
    return target;
}

/**
 * @brief Display current deck status
 */
void MixingEngineService::displayDeckStatus() const {
    std::cout << "\n=== Deck Status ===\n";
    for (size_t i = 0; i < 2; ++i) {
        if (decks[i])
            std::cout << "Deck " << i << ": " << decks[i]->get_title() << "\n";
        else
            std::cout << "Deck " << i << ": [EMPTY]\n";
    }
    std::cout << "Active Deck: " << active_deck << "\n";
    std::cout << "===================\n";
}

/**
 * TODO: Implement can_mix_tracks method
 * 
 * Check if two tracks can be mixed based on BPM difference.
 * 
 * @param track: Track to check for mixing compatibility
 * @return: true if BPM difference <= tolerance, false otherwise
 */
bool MixingEngineService::can_mix_tracks(const PointerWrapper<AudioTrack>& track) const {
    // Verify that active deck is not empty
    if (decks[active_deck] == nullptr) {
        return false;
    }
    
    // Verify that the input track wrapper contains a valid pointer
    if (!track || track.get() == nullptr) {
        return false;
    }
    
    // Get BPM values from both active deck and new track
    int active_bpm = decks[active_deck]->get_bpm();
    int new_bpm = track->get_bpm();
    
    // Calculate absolute BPM difference
    int bpm_diff = std::abs(active_bpm - new_bpm);
    
    // Return true if difference <= tolerance
    return bpm_diff <= bpm_tolerance;
}

/**
 * TODO: Implement sync_bpm method
 * @param track: Track to synchronize with active deck
 */
void MixingEngineService::sync_bpm(const PointerWrapper<AudioTrack>& track) const {
    // Verify both active deck and new track are valid
    if (decks[active_deck] == nullptr || !track || track.get() == nullptr) {
        std::cout << "[Sync BPM] Cannot sync - one of the decks is empty.\n";  
        return;
    }

    // Get original BPM from the new track for logging
    int original_bpm = track->get_bpm();

    // Calculate average BPM
    int active_bpm = decks[active_deck]->get_bpm();
    int average_bpm = (active_bpm + original_bpm) / 2;

    // Update the BPM
    track->set_bpm(average_bpm);

    std::cout << "[Sync BPM] Syncing BPM from " << original_bpm 
              << " to " << average_bpm << "\n";
}
