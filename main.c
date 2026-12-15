#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_mixer.h>

// Define the maximum length for a song name and file path
#define MAX_NAME_LENGTH 100
#define MAX_PATH_LENGTH 256

// Structure for a song node in the circular doubly linked list
typedef struct Song {
    char name[MAX_NAME_LENGTH];
    char path[MAX_PATH_LENGTH];
    Mix_Music *music;
    struct Song *prev;
    struct Song *next;
} Song;

// Global head pointer for the playlist
Song *head = NULL;
Song *current_song = NULL;
int is_paused = 0;

// Function to create a new song node
Song *createSong(const char *name, const char *path) {
    Song *newSong = (Song *)malloc(sizeof(Song));
    if (newSong == NULL) {
        perror("Memory allocation failed");
        exit(EXIT_FAILURE);
    }

    strncpy(newSong->name, name, MAX_NAME_LENGTH - 1);
    newSong->name[MAX_NAME_LENGTH - 1] = '\0';
    strncpy(newSong->path, path, MAX_PATH_LENGTH - 1);
    newSong->path[MAX_PATH_LENGTH - 1] = '\0';
    newSong->music = NULL;
    newSong->prev = newSong;
    newSong->next = newSong;
    return newSong;
}

// Function to add a song to the circular doubly linked list
void addSong(const char *name, const char *path) {
    Song *newSong = createSong(name, path);

    if (head == NULL) {
        head = newSong;
        head->music = Mix_LoadMUS(head->path);
        if (!head->music) {
            fprintf(stderr, "Failed to load music %s: %s\n", head->name, Mix_GetError());
        }
    } else {
        Song *tail = head->prev;
        newSong->prev = tail;
        newSong->next = head;
        tail->next = newSong;
        head->prev = newSong;
        newSong->music = Mix_LoadMUS(newSong->path);
        if (!newSong->music) {
            fprintf(stderr, "Failed to load music %s: %s\n", newSong->name, Mix_GetError());
        }
    }
}

// Function to display the playlist
void displayPlaylist() {
    if (head == NULL) {
        printf("Playlist is empty.\n");
        return;
    }

    printf("\n--- Playlist ---\n");
    Song *temp = head;
    int count = 1;
    do {
        printf("%d. %s\n", count++, temp->name);
        temp = temp->next;
    } while (temp != head);
    printf("----------------\n");
}

// Function to play a song
void playSong(Song *song) {
    if (Mix_PlayingMusic()) {
        Mix_HaltMusic();
    }

    if (song != NULL && song->music != NULL) {
        printf("Now playing: %s\n", song->name);
        Mix_PlayMusic(song->music, -1); // -1 for infinite loop
        current_song = song;
        is_paused = 0;
    } else {
        printf("Error: Song file not loaded or node is NULL.\n");
    }
}

// Function to go to the next song
void nextSong() {
    if (current_song != NULL) {
        playSong(current_song->next);
    } else if (head != NULL) {
        playSong(head);
    } else {
        printf("Playlist is empty.\n");
    }
}

// Function to go to the previous song
void prevSong() {
    if (current_song != NULL) {
        playSong(current_song->prev);
    } else if (head != NULL) {
        playSong(head);
    } else {
        printf("Playlist is empty.\n");
    }
}

// Function to toggle pause/resume
void togglePauseResume() {
    if (Mix_PlayingMusic()) {
        if (is_paused) {
            Mix_ResumeMusic();
            is_paused = 0;
            printf("Resumed.\n");
        } else {
            Mix_PauseMusic();
            is_paused = 1;
            printf("Paused.\n");
        }
    } else if (current_song != NULL) {
        // If music is not playing but we have a current song, resume it
        Mix_ResumeMusic();
        is_paused = 0;
        printf("Resumed.\n");
    } else {
        printf("No song is currently playing.\n");
    }
}

// Function to initialize SDL2 and SDL2_mixer
void initSDL() {
    if (SDL_Init(SDL_INIT_AUDIO) < 0) {
        fprintf(stderr, "SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        exit(1);
    }

    if (Mix_OpenAudio(44100, MIX_DEFAULT_FORMAT, 2, 2048) < 0) {
        fprintf(stderr, "SDL_mixer could not initialize! SDL_mixer Error: %s\n", Mix_GetError());
        exit(1);
    }
}

// Function to free resources
void cleanup() {
    Song *temp = head;
    if (head != NULL) {
        do {
            Song *to_free = temp;
            temp = temp->next;
            Mix_FreeMusic(to_free->music);
            free(to_free);
        } while (temp != head);
    }

    Mix_CloseAudio();
    SDL_Quit();
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;
    initSDL();

    // The audio files must be in the same directory as the executable
    addSong("Song 1 ", "song1.mp3");
    addSong("Song 2 ", "song2.mp3");
    addSong("Song 3 ", "song3.mp3");

    if (head != NULL) {
        current_song = head;
    }

    int choice;
    do {
        printf("\n--- Music Player Menu ---\n");
        printf("1. Display Playlist\n");
        printf("2. Select a song to play\n");
        printf("3. Next Song\n");
        printf("4. Previous Song\n");
        printf("5. Pause/Resume\n");
        printf("6. Exit\n");
        printf("Enter your choice: ");
        scanf("%d", &choice);

        switch (choice) {
            case 1:
                displayPlaylist();
                break;
            case 2: {
                displayPlaylist();
                printf("Enter song number to play: ");
                int song_num;
                scanf("%d", &song_num);

                if (head != NULL) {
                    Song *temp = head;
                    for (int i = 1; i < song_num; i++) {
                        temp = temp->next;
                        if (temp == head && i < song_num) {
                            printf("Invalid song number.\n");
                            temp = NULL;
                            break;
                        }
                    }
                    if (temp != NULL) {
                        playSong(temp);
                    }
                } else {
                    printf("Playlist is empty.\n");
                }
                break;
            }
            case 3:
                nextSong();
                break;
            case 4:
                prevSong();
                break;
            case 5:
                togglePauseResume();
                break;
            case 6:
                printf("Exiting music player.\n");
                break;
            default:
                printf("Invalid choice. Please try again.\n");
        }
    } while (choice != 6);

    cleanup();
    return 0;
}
