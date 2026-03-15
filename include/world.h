#ifndef INCLUDE_WORLD_H_
#define INCLUDE_WORLD_H_ 1

#include "FastNoiseLite.h"

#include <ogc/gu.h>

namespace std {
    // Custom hash function for std::pair<short, short>
    template<>
    struct hash<std::pair<short, short>> {
        // Combines the hashes of both elements in the pair
        std::size_t operator()(const std::pair<short, short>& p) const noexcept {
            // Hash each element of the pair
            std::size_t h1 = std::hash<short>{}(p.first);
            std::size_t h2 = std::hash<short>{}(p.second);

            // Combine the two hashes using XOR and bit-shifting
            return h1 ^ (h2 << 1); // Combined hash value
        }
    };
}

namespace poyo {
    class Chunk;
    struct Frustum;
    class World {
     public:
        World();
        ~World();

        void generateLand(S16 Radius = 1);

        int getGroundHeight(int worldX, int worldZ) const;

        static bool isValidPosition(S16 x, S16 y, S16 z) {
            return x >= 0 && x < CHUNK_SIZE && y >= 0 && y < CHUNK_HEIGHT && z >= 0 && z < CHUNK_SIZE;
        }

        static bool isValidPosition(const CubePosition& pos) {
            return pos.x >= 0 && pos.x < CHUNK_SIZE && pos.y >= 0 && pos.y < CHUNK_HEIGHT && pos.z >= 0 && pos.z < CHUNK_SIZE;
        }
        
        Chunk* getChunk(S16 chunkX, S16 chunkZ);
        const Vector<UPtr<Chunk>>& getChunks() const {
            return chunks_;
        }

        U16 NChunks() const {
            return static_cast<U16>(chunks_.size());
        }
        
        void occludeChunkBlocks();
        void occludeChunkBlocksFaces() const;

        void calculateChunksAround(int playerX, int playerZ, Vector<Chunk*>& chunksToRender);
        void calculateChunksInFrustum(const Frustum& frustum, Vector<Chunk*>& chunksToRender);
        
        U16 renderChunksAround(int playerX, int playerZ, U8* waterTexCoords);
        U16 renderChunksInFrustum(const Frustum& frustum, U8* waterTexCoords) const;
        U16 render(U8* waterTexCoords) const;

        U16 render(const Vector<Chunk*>& chunksToRender, U8* waterTexCoords) const; //for chunks around and in frustum

        void renderChunksBoundings() const;
        
        U64 validBlocks_ = 0;
        U64 validFaces_ = 0;
        U16 nTrees_ = 0;
     private:
        Vector<UPtr<Chunk>> chunks_;
        HashMap<Pair<S16, S16>, U16> positionMap_;

        FastNoiseLite noiseLite_;

        void generateLandChunk(Chunk& chunk, S16 chunkX, S16 chunkZ);
        Chunk& getOrCreateChunkForLand(S16 chunkX, S16 chunkZ);

        //Trees Stuff
        bool shouldPlaceTree(int localX, int baseY, int localZ, Chunk& chunk) const;
        void placeTree(Chunk& chunk, int x, int y, int z);

#ifdef KIRBY_EASTER_EGG
        //Kirby Stuff
        bool shouldPlaceKirby(int localX, int baseY, int localZ, Chunk& chunk) const;
     public:
        U16 NKirbys;
        struct KirbyTransformInfo {
            struct Transform transform;
            Mtx modelMatrix;
            bool visible = true;
            size_t CHUNK_ID = 0;

            KirbyTransformInfo(Transform trans) : transform(std::move(trans)), modelMatrix() {}
        };
        Vector<KirbyTransformInfo> kirbyTransforms_;
#endif
    };
}


#endif