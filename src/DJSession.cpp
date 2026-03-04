
#include "DJSession.h"
#include <iostream>
#include <algorithm>
#include <sstream>
#include <dirent.h>

// ========== CONSTRUCTORS & RULE OF 5 ==========


DJSession::DJSession(const std::string& name, bool play_all)
    : session_name(name),
    library_service(),
    controller_service(),
    mixing_service(),
    config_manager(),
    session_config(),
    track_titles(),
    play_all(play_all),
    stats()
      {
    std::cout << "DJ Session System initialized: " << session_name << std::endl;
}


DJSession::~DJSession() {
    std::cout << "Shutting down DJ Session System: " << session_name << std::endl;
}

// ========== CORE FUNCTIONALITY ==========
bool DJSession::load_playlist(const std::string& playlist_name)  {
    std::cout << "[System] Loading playlist: " << playlist_name << "\n";
    
    // Find the playlist in the session config
    auto it = session_config.playlists.find(playlist_name);
    if (it == session_config.playlists.end()) {
        std::cerr << "[ERROR] Playlist '" << playlist_name << "' not found in configuration.\n";
        return false;
    }
    
    // Load playlist from track indices
    library_service.loadPlaylistFromIndices(playlist_name, it->second);
    
    if (library_service.getPlaylist().is_empty()) {
        return false;
    }
    
    track_titles = library_service.getTrackTitles();
    return true;
}

/**
 * TODO: Implement load_track_to_controller method
 * 
 * REQUIREMENTS:
 * 1. Track Retrieval
 *    - Find track in library using track name
 *    - Handle case when track is not found
 *    - Update error stats if track not found
 * 
 * 2. Controller Loading
 *    - Delegate loading to controller_service
 *    - Pass track by reference to controller
 * 
 * 3. Return Values
 *    1: Cache HIT
 *    0: Cache MISS (or error)
 *   -1: Cache MISS with eviction
 * 
 * @param track_name: Name of track to load
 * @return: Cache operation result code

 */
int DJSession::load_track_to_controller(const std::string& track_name) {
    AudioTrack* raw_track_ptr = library_service.findTrack(track_name);

    if (!raw_track_ptr) {
        std::cerr << "[ERROR] Track: \"" << track_name << "\" not found in library\n";
        stats.errors++;
        return 0;
    }

    std::cout << "[System] Loading track '" << track_name << "' to controller...\n";
    int result = controller_service.loadTrackToCache(*raw_track_ptr);

    if (result == 1) {
        // Cache HIT
        stats.cache_hits++;
    }
    else if (result == 0) {
        // Cache MISS without eviction
        stats.cache_misses++;
    }
    else if (result == -1) {
        // Cache MISS with eviction
        stats.cache_misses++;
        stats.cache_evictions++;
    }

    // Display cache status
    controller_service.displayCacheStatus();
    
    // // Log cache result AFTER status display
    // if (result == 1) {
    //     std::cout << "[Cache] HIT - Track already in cache" << std::endl;
    // } else if (result == 0) {
    //     std::cout << "[Cache] MISS - Track loaded to cache" << std::endl;
    // } else if (result == -1) {
    //     std::cout << "[Cache] MISS with EVICTION - LRU track removed" << std::endl;
    // }

    return result;

}

/**
 * TODO: Implement load_track_to_mixer_deck method
 * 
 * @param track_title: Title of track to load to mixer
 * @return: Whether track was successfully loaded to a deck
 */
bool DJSession::load_track_to_mixer_deck(const std::string& track_title) {
    // std::cout << "[System] Delegating track transfer to MixingEngineService for: " << track_title << std::endl;
    
    AudioTrack* cached_track = controller_service.getTrackFromCache(track_title);

    if (!cached_track) {
        std::cerr << "[ERROR] Track: \"" << track_title << "\" not found in cache\n";
        stats.errors++;
        return false;
    }

    std::cout << "[System] Delegating track transfer to MixingEngineService for: " 
              << track_title << std::endl;

    int deck_index = mixing_service.loadTrackToDeck(*cached_track);

    if (deck_index == -1) {
        std::cout << "[ERROR] Track: \"" << track_title << "\" failed to clone\n";
        stats.errors++;
        return false;
    }
    
    if (deck_index == 0) {
        stats.deck_loads_a++;
        stats.transitions++;

    } else if (deck_index == 1) {
        stats.deck_loads_b++;
        stats.transitions++;
    }

    return true;
}

/**
 * @brief Main simulation loop that orchestrates the DJ performance session.
 * @note Updates session statistics (stats) throughout processing
 * @note Calls print_session_summary() to display results after playlist completion
 */
void DJSession::simulate_dj_performance() {
    std::cout << "=== DJ Controller System ===" << std::endl;
    std::cout << "Starting interactive DJ session..." << std::endl;
    // 1. Load configuration
    if (!load_configuration()) {
        std::cerr << "[ERROR] Failed to load configuration. Aborting session." << std::endl;
        return;
    }
    
    // 2. Build track library from config
    library_service.buildLibrary(session_config.library_tracks);
    
    // 3. Get available playlists from config
    if (session_config.playlists.empty()) {
        std::cerr << "[ERROR] No playlists found in configuration. Aborting session." << std::endl;
        return;
    }
    std::cout << "\nStarting DJ performance simulation..." << std::endl;
    std::cout << "BPM Tolerance: " << session_config.bpm_tolerance << " BPM" << std::endl;
    std::cout << "Auto Sync: " << (session_config.auto_sync ? "enabled" : "disabled") << std::endl;
    std::cout << "Cache Capacity: " << session_config.controller_cache_size << " slots (LRU policy)" << std::endl;
    std::cout << "\n--- Processing Tracks ---" << std::endl;

    while (true) {
        std::string selected_playlist;
        
        if (play_all) {
            // All-Playlists Mode: iterate through all playlists in sorted order
            static std::vector<std::string> all_playlist_names;
            static size_t current_playlist_index = 0;
            
            // Initialize list on first iteration
            if (current_playlist_index == 0 && all_playlist_names.empty()) {
                for (const auto& pair : session_config.playlists) {
                    all_playlist_names.push_back(pair.first);
                }
                std::sort(all_playlist_names.begin(), all_playlist_names.end());
            }
            
            // Check if we've processed all playlists
            if (current_playlist_index >= all_playlist_names.size()) {
                break;
            }
            
            selected_playlist = all_playlist_names[current_playlist_index];
            current_playlist_index++;
            
        } else {
            // Interactive Mode: user selects playlist
            selected_playlist = display_playlist_menu_from_config();
            
            // User cancelled
            if (selected_playlist.empty()) {
                std::cout << "Session cancelled by user." << std::endl;
                break;
            }
        }
        
        // 5. Load the selected playlist
        if (!load_playlist(selected_playlist)) {
            std::cerr << "[ERROR] Failed to load playlist: " << selected_playlist << std::endl;
            if (!play_all) {
                continue; // In interactive mode, prompt again
            } else {
                continue; // In play_all mode, skip to next playlist
            }
        }
        
        // 6. Track Processing Loop
    for (const std::string& track_title : track_titles) {
        std::cout << "\n--- Processing: " << track_title << " ---" << std::endl;
        
        // Increment tracks processed
        stats.tracks_processed++;
        
        // Cache Loading Phase
        load_track_to_controller(track_title);
        // Note: cache statistics already updated inside load_track_to_controller
        
        // Deck Loading Phase
        bool deck_load_success = load_track_to_mixer_deck(track_title);
        
        if (!deck_load_success) {
            // Error already logged and counted
            continue;
        }
    }
        
        // 7. Print session summary after processing playlist
        print_session_summary();
        
        // 8. Reset statistics for next playlist
        stats.tracks_processed = 0;
        stats.cache_hits = 0;
        stats.cache_misses = 0;
        stats.cache_evictions = 0;
        stats.deck_loads_a = 0;
        stats.deck_loads_b = 0;
        stats.transitions = 0;
        stats.errors = 0;
        
        // In play_all mode, continue to next playlist
        if (play_all) {
            std::cout << "\n" << std::endl;
        }
    }
    
    std::cout << "\nSession cancelled by user or all playlists played." << std::endl;
}


/* 
 * Helper method to load session configuration from file
 * 
 * @return: true if configuration loaded successfully; false on error
 */
bool DJSession::load_configuration() {
    const std::string config_path = "input_2/dj_config.txt";
    
    std::cout << "Loading configuration from: " << config_path << std::endl;
    
    if (!SessionFileParser::parse_config_file(config_path, session_config)) {
        std::cerr << "[ERROR] Failed to parse configuration file: " << config_path << std::endl;
        return false;
    }
    
    std::cout << "Configuration loaded successfully." << std::endl;
    std::cout << "BPM Tolerance: " << session_config.bpm_tolerance << " BPM" << std::endl;
    std::cout << "Auto Sync: " << (session_config.auto_sync ? "enabled" : "disabled") << std::endl;
    std::cout << "Cache Size: " << session_config.controller_cache_size << " slots" << std::endl;
    mixing_service.set_auto_sync(session_config.auto_sync);
    mixing_service.set_bpm_tolerance(session_config.bpm_tolerance);
    //update cache size in LRUCache
    controller_service.set_cache_size(session_config.controller_cache_size);
    return true;
}

std::string DJSession::display_playlist_menu_from_config() {
    if (session_config.playlists.empty()) {
        return "";
    }
    
    std::cout << "\n=== Available Playlists ===" << std::endl;
    
    // Build sorted list of playlist names
    std::vector<std::string> playlist_names;
    for (const auto& pair : session_config.playlists) {
        playlist_names.push_back(pair.first);
    }
    std::sort(playlist_names.begin(), playlist_names.end());
    
    // Display numbered list
    for (size_t i = 0; i < playlist_names.size(); ++i) {
        std::cout << (i + 1) << ". " << playlist_names[i] << std::endl;
    }
    std::cout << "0. Cancel" << std::endl;
    
    // Prompt for user selection with validation
    int selection = -1;
    while (true) {
        std::cout << "\nSelect a playlist (1-" << playlist_names.size() << ", 0 to cancel): ";
        std::string input;
        
        if (!std::getline(std::cin, input)) {
            std::cout << "\n[ERROR] Input error. Cancelling session." << std::endl;
            return "";
        }
        
        std::stringstream ss(input);
        if (ss >> selection && ss.eof()) {
            if (selection == 0) {
                return "";
            } else if (selection >= 1 && selection <= static_cast<int>(playlist_names.size())) {
                std::string selected_name = playlist_names[selection - 1];
                std::cout << "Selected: " << selected_name << std::endl;
                return selected_name;
            }
        }
        
        std::cout << "Invalid selection. Please enter a number between 1 and " 
                  << playlist_names.size() << ", or 0 to cancel." << std::endl;
    }
}

void DJSession::print_session_summary() const {
    std::cout << "\n=== DJ Session Summary ===" << std::endl;
    std::cout << "Session: " << session_name << std::endl;
    std::cout << "Tracks processed: " << stats.tracks_processed << std::endl;
    std::cout << "Cache hits: " << stats.cache_hits << std::endl;
    std::cout << "Cache misses: " << stats.cache_misses << std::endl;
    std::cout << "Cache evictions: " << stats.cache_evictions << std::endl;
    std::cout << "Deck A loads: " << stats.deck_loads_a << std::endl;
    std::cout << "Deck B loads: " << stats.deck_loads_b << std::endl;
    std::cout << "Transitions: " << stats.transitions << std::endl;
    std::cout << "Errors: " << stats.errors << std::endl;
    std::cout << "=== Session Complete ===" << std::endl;
}