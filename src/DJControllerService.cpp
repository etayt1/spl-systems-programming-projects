#include "DJControllerService.h"
#include "MP3Track.h"
#include "WAVTrack.h"
#include <iostream>
#include <memory>

DJControllerService::DJControllerService(size_t cache_size)
    : cache(cache_size) {}
/**
 * TODO: Implement loadTrackToCache method
 */
int DJControllerService::loadTrackToCache(AudioTrack& track) {
    std::string title = track.get_title();

    // (a) Check if track with the same title exists in cache 
    if (cache.contains(title)){
        cache.get(title);
        return 1; //HIT
    }
    
    // (b) MISS - need to clone and insert
    PointerWrapper<AudioTrack> cloned_track = track.clone();

    if (cloned_track.get() == nullptr){
        std::cout << "[ERROR] Track: \"" << title << "\" failed to clone\n";
        return 0;
    }

    // Prepare the track
    cloned_track->load();
    cloned_track->analyze_beatgrid();

    // Insert to cache
    bool eviction_occurred = cache.put(std::move(cloned_track));

    if (eviction_occurred){
        displayCacheStatus();
        return -1; // MISS with eviction
    }
    else{
        return 0; // MISS without eviction
    }
}

void DJControllerService::set_cache_size(size_t new_size) {
    cache.set_capacity(new_size);
}
//implemented
void DJControllerService::displayCacheStatus() const {
    std::cout << "\n=== Cache Status ===\n";
    cache.displayStatus();
    std::cout << "====================\n";
}

/**
 * TODO: Implement getTrackFromCache method
 */
AudioTrack* DJControllerService::getTrackFromCache(const std::string& track_title) {
    AudioTrack* ptr = cache.get(track_title);
    return ptr; 
}
