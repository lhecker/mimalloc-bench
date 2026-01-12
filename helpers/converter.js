// Converts a recording made with Rohitab's API Monitor into a series of
// alloc/free calls for recording.h. Quick & dirty, written mostly by AI.

import * as fs from 'fs';

const calls = [];
const data = fs.readFileSync('data.txt', 'utf-8');
const lines = data.trim().split('\n');
const ptrToId = new Map();
const freeList = [];
let nextId = 0;

for (const line of lines) {
    const fields = line.split('\t');
    if (fields.length < 6 || fields[0] === '#') {
        continue;
    }

    // Filter by Thread=1 (main thread)
    const thread = fields[2];
    if (thread !== '1') {
        continue;
    }

    const api = fields[4];

    if (api.startsWith('HeapAlloc')) {
        // HeapAlloc ( 0x..., 0, 178 )
        const match = api.match(/HeapAlloc *\( *0x[0-9a-f]+, *(\w+), *(\d+) *\)/);
        // Return value is the pointer (e.g., 0x000002dd572f26a0)
        const ptrMatch = fields[5].match(/0x([0-9a-f]+)/);

        if (match && ptrMatch) {
            const flags = match[1];
            const size = match[2];
            const ptr = ptrMatch[1];
            let id = ptrToId.get(ptr);

            if (id === undefined) {
                if (freeList.length > 0) {
                    id = freeList.pop();
                } else {
                    id = nextId++;
                }
                ptrToId.set(ptr, id);
            }

            if (flags === '0') {
                calls.push(`allocs[${id}] = alloc(${size});`);
                continue;
            } else if (flags === 'HEAP_ZERO_MEMORY') {
                calls.push(`allocs[${id}] = alloc_zeroed(${size});`);
                continue;
            }
        }
    } else if (api.startsWith('HeapReAlloc')) {
        // HeapFree ( 0x..., 0, 0x000002dd572f26a0 )
        const match = api.match(/HeapReAlloc *\( *0x[0-9a-f]+, *0, *0x([0-9a-f]+), *(\d+) *\)/);

        if (match) {
            const ptr = match[1];
            const newSize = match[2];
            const id = ptrToId.get(ptr);

            if (id === undefined) {
                continue;
            }

            calls.push(`allocs[${id}] = realloc(allocs[${id}], ${newSize});`);
            continue;
        }
    } else if (api.startsWith('HeapFree')) {
        // HeapFree ( 0x..., 0, 0x000002dd572f26a0 )
        const match = api.match(/HeapFree *\( *0x[0-9a-f]+, *0, *0x([0-9a-f]+) *\)/);

        if (match) {
            const ptr = match[1];
            const id = ptrToId.get(ptr);

            if (id === undefined) {
                continue; // Rohitab's API Monitor attaches slightly after some HeapAllocs already occurred.
            }

            calls.push(`free(allocs[${id}]);`);

            freeList.push(id);
            ptrToId.delete(ptr);
            continue;
        }
    } else if (api.startsWith('HeapSize')) {
        // HeapFree ( 0x..., 0, 0x000002dd572f26a0 )
        const match = api.match(/HeapSize *\( *0x[0-9a-f]+, *0, *0x([0-9a-f]+) *\)/);

        if (match) {
            const ptr = match[1];
            const id = ptrToId.get(ptr);

            if (id === undefined) {
                continue;
            }

            calls.push(`size(allocs[${id}]);`);
            continue;
        }
    }

    console.error(`Error: Unexpected API call: ${api}`);
    process.exit(1);
}

// Remove trailing frees to minimize redundant calls.
// We'll free them all at the end.
while (calls.length > 0) {
    const match = calls[calls.length - 1].match(/free\(allocs\[(\d+)\]\);/);
    if (!match) {
        break;
    }

    const id = parseInt(match[1], 10);
    ptrToId.set(id, id);
    calls.pop();
}

// Now free any remaining allocated pointers...
const leftover = Array.from(ptrToId.values());
leftover.sort((a, b) => a - b);

// Group consecutive IDs into ranges
let i = 0;
while (i < leftover.length) {
    const start = leftover[i];
    let end = start;

    // Find the end of consecutive sequence
    while (i + 1 < leftover.length && leftover[i + 1] === end + 1) {
        i++;
        end = leftover[i];
    }

    // If we have a range of 3 or more consecutive IDs, use a loop
    if (end - start >= 2) {
        calls.push(`for (int i = ${start}; i < ${end + 1}; i++) free(allocs[i]);`);
    } else {
        // Emit individual free calls for the range
        for (let id = start; id <= end; id++) {
            calls.push(`free(allocs[${id}]);`);
        }
    }

    i++;
}

console.log(`void* allocs[${nextId}];\n`);
console.log(calls.join('\n'));
