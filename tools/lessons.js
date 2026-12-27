// The step-by-step lessons at the top of each Learn page, and the course they belong to.
//
// A lesson runs one fixed example through the C++ core and splits its trace into 4-8 steps:
//   example  { algo, sample, source, target, options } or { demo: 'astar.gps' }
//   steps    [{ label, title, text, tag, from, to, focus }]
//     label  a word or two for the step's pill
//     tag    'Concept' (first step), 'Watch', or 'Recap' (last step)
//     from, to  trace step indexes (inclusive) to play; 'end' is the last step
//     focus  { labels: ['A', 'B'] } vertices, or { cols: [0, 1] } strip columns, for the camera
// `node tools/build-site.js --check` runs every example and rejects ranges or focus that do not fit.
'use strict';

const course = [
  { chapter: 'First steps', ids: ['algorithm-basics', 'big-o', 'arrays', 'searching'] },
  { chapter: 'Data structures', ids: ['stack', 'queue', 'heap', 'hash-table'] },
  { chapter: 'Sorting and recursion', ids: ['recursion', 'insertion-sort', 'merge-sort', 'quicksort'] },
  { chapter: 'Graphs and trees', ids: ['graph', 'graph-types', 'tree', 'tree-types'] },
  { chapter: 'Graph search', ids: ['bfs', 'dfs', 'cycle'] },
  { chapter: 'Shortest paths', ids: ['dijkstra', 'astar', 'greedy'] },
  { chapter: 'Flow and paths', ids: ['maxflow', 'vdp'] },
  { chapter: 'Puzzles', ids: ['queens', 'tsp'] },
  { chapter: 'Numbers behind encryption', ids: ['binary', 'modulo'] },
  { chapter: 'Ciphers', ids: ['caesar', 'vigenere', 'xor', 'aes'] },
  { chapter: 'Public keys', ids: ['rsa', 'diffie-hellman', 'signatures'] },
  { chapter: 'Hashing', ids: ['sha256', 'hmac', 'password-hashing', 'merkle'] },
  { chapter: 'Games and planning', ids: ['minimax', 'qlearning'] },
  { chapter: 'How machines learn', ids: ['data-points', 'learning'] },
  { chapter: 'Machine learning', ids: ['kmeans', 'perceptron', 'network', 'dtree'] },
];

const lessons = {
  'algorithm-basics': {
    example: { algo: 'algorithm-basics', options: { mode: 'largest', message: '12, 7, 25, 9, 31, 18' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A recipe for a computer',
        text: 'An algorithm is a list of clear steps that turns an input into an output. Here the input is six numbers and the output should be the largest one. You see it at once, but a computer can only look at one number at a time.',
      },
      {
        label: 'Remember one', tag: 'Watch', from: 1, to: 1, focus: {},
        title: 'Start with the first number',
        text: 'We need to remember only one thing: the largest number so far. We have seen just one number, 12, so that is the largest for now.',
      },
      {
        label: 'Compare', tag: 'Watch', from: 2, to: 3, focus: {},
        title: 'Look at the next number',
        text: '7 is not larger than 12, so nothing changes. 25 is larger, so we remember 25 instead.',
      },
      {
        label: 'Repeat', tag: 'Watch', from: 4, to: 6, focus: {},
        title: 'The same step again and again',
        text: 'Repeating a step is called a loop. 9 changes nothing, 31 is a new largest number, 18 changes nothing. Watch the lit line in the simulator: the same few lines run each time.',
      },
      {
        label: 'Output', tag: 'Watch', from: 7, to: 7, focus: {},
        title: 'No numbers left: done',
        text: 'The output is 31. It took 5 comparisons for 6 numbers. With 1000 numbers it would take 999.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Input, steps, output',
        text: 'Every algorithm in this course works like this: something goes in, exact steps follow, something comes out. Next: how do we know whether an algorithm is fast?',
      },
    ],
  },
  'big-o': {
    example: { algo: 'big-o', options: { size: '1000' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Count steps, not seconds',
        text: 'A new computer is faster than an old one, so seconds say little about an algorithm. Instead we ask: when the input grows, how does the number of steps grow? That is what Big-O says.',
      },
      {
        label: 'O(1), O(log n)', tag: 'Watch', from: 1, to: 2, focus: {},
        title: 'The flat ones',
        text: 'O(1) always takes the same work. O(log n) grows very slowly: doubling the input adds only one step. Both lines stay close to the bottom.',
      },
      {
        label: 'O(n)', tag: 'Watch', from: 3, to: 3, focus: {},
        title: 'Twice the input, twice the work',
        text: 'Finding the largest number is O(n), because every number needs one look. The line goes up steadily.',
      },
      {
        label: 'O(n log n), O(n²)', tag: 'Watch', from: 4, to: 5, focus: {},
        title: 'The steep ones',
        text: 'Good sorting is O(n log n), a little steeper than O(n). O(n²) compares every item with every other one, and its curve shoots out of the picture.',
      },
      {
        label: 'Double it', tag: 'Watch', from: 6, to: 8, focus: {},
        title: '4 items, 8 items, 16 items',
        text: 'With 4 items they are close: 1, 2, 4, 8 and 16 steps. With 16 items O(log n) needs 4 steps and O(n²) needs 256.',
      },
      {
        label: 'Large inputs', tag: 'Watch', from: 9, to: 9, focus: {},
        title: 'Now 1000 items',
        text: 'O(log n) needs about 10 steps, O(n) needs 1000 and O(n²) a million. The larger the input, the more the kind of algorithm matters.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Only the shape counts',
        text: 'From fast to slow: O(1), O(log n), O(n), O(n log n), O(n²). Every page here shows the Big-O of its algorithm. Next: how lists are stored, and why that changes the Big-O.',
      },
    ],
  },
  arrays: {
    example: { algo: 'arrays', options: { item: '2', message: 'Ann, Bob, Cat, Dan, Eve', message2: 'Max' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Two ways to keep a list',
        text: 'The top row is an array: the items sit side by side, like seats in a row. The bottom row is a linked list: every item knows only where the next one is, like a treasure hunt. Counting starts at 0.',
      },
      {
        label: 'Read: array', tag: 'Watch', from: 1, to: 1, focus: {},
        title: 'Jump straight there',
        text: 'We want item 2. In an array its place is simply start + 2, so the computer goes straight to Cat. That is O(1).',
      },
      {
        label: 'Read: list', tag: 'Watch', from: 2, to: 4, focus: {},
        title: 'Follow the arrows',
        text: 'In a linked list we know only the first node. We go from Ann to Bob to Cat. For a long list this can be a long walk: O(n).',
      },
      {
        label: 'Add: array', tag: 'Watch', from: 5, to: 8, focus: {},
        title: 'Everyone moves over',
        text: 'Now Max should take place 2. There is no free seat, so Eve, Dan and Cat move one place right, one after another. Then Max can sit down. Adding is O(n).',
      },
      {
        label: 'Add: list', tag: 'Watch', from: 9, to: 10, focus: {},
        title: 'Change two arrows',
        text: 'Max can lie anywhere. Max points to Cat, and Bob points to Max. Nobody moves. Once you are at the right place, adding is O(1).',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Neither is always better',
        text: 'Arrays are quick to read, linked lists are quick to change. In practice most programs use arrays. Next: how to find something in a list.',
      },
    ],
  },
  searching: {
    example: { algo: 'searching', options: { message: '42, 7, 61, 19, 88, 3, 34, 70, 12, 55, 25', key: '70' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Where is 70?',
        text: 'There are 11 numbers, and we want to know whether 70 is one of them. The simple way is to look at them one by one. That is linear search.',
      },
      {
        label: 'Linear', tag: 'Watch', from: 1, to: 8, focus: {},
        title: 'One after another',
        text: 'We find 70 after 8 looks. If it were the last number, we would need 11. For n numbers it can take n looks: O(n).',
      },
      {
        label: 'Sort first', tag: 'Watch', from: 9, to: 9, focus: {},
        title: 'A sorted list helps',
        text: 'Here are the same numbers from small to large. Now every number tells us something: everything to its left is smaller, everything to its right is larger.',
      },
      {
        label: 'Halve it', tag: 'Watch', from: 10, to: 13, focus: {},
        title: 'Look at the middle',
        text: 'The middle is 34. 70 is larger, so the left part and the middle are out: 5 numbers left. The next middle is 61, and again the left part is out: 2 left.',
      },
      {
        label: 'Found', tag: 'Watch', from: 14, to: 14, focus: {},
        title: 'Three looks were enough',
        text: 'The next look is at 70 itself. Binary search took 3 looks where linear search took 8.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: '20 looks for a million',
        text: 'Every look throws away half, so binary search is O(log n). It only works on a sorted list. You know the first steps now. Next: the stack, a simple way to store things that many algorithms use.',
      },
    ],
  },
  'stack': {
    example: { algo: 'stack', options: { message: 'A, B, C, remove, D, remove, remove' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A pile of plates',
        text: 'You put a clean plate on top of the pile, and you take the next plate from the top. A stack works the same way: you only ever touch the top.',
      },
      {
        label: 'Push', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Add on top',
        text: 'Adding is called push. We push A, then B, then C. C is on top now.',
      },
      {
        label: 'Pop', tag: 'Watch', from: 4, to: 4, focus: {},
        title: 'Take from the top',
        text: 'Taking an item off is called pop. We get C, the newest item. To reach A we would have to take B off first.',
      },
      {
        label: 'Mix them', tag: 'Watch', from: 5, to: 7, focus: {},
        title: 'Push and pop as you need',
        text: 'D goes on top of B and leaves again at once. Then B follows. Only A is left, the first one we added.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Last in, first out',
        text: 'Push and pop take one step each, however tall the stack is. Your Undo button works like this: it takes back the newest change first. Next: the queue, which does it the other way round.',
      },
    ],
  },
  'queue': {
    example: { algo: 'queue', options: { message: 'Ann, Bob, Cat, remove, Dan, remove' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A line at the checkout',
        text: 'Whoever comes first is served first, and new people join at the end. A queue in a computer is just as fair.',
      },
      {
        label: 'Enqueue', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Join at the back',
        text: 'Joining is called enqueue. Ann comes first, so Ann is at the front. Bob and Cat wait behind Ann.',
      },
      {
        label: 'Dequeue', tag: 'Watch', from: 4, to: 4, focus: {},
        title: 'Leave at the front',
        text: 'Leaving is called dequeue. Ann is served first, and now Bob is at the front. Nobody has to move: the program only remembers where the front is.',
      },
      {
        label: 'Carry on', tag: 'Watch', from: 5, to: 6, focus: {},
        title: 'Come and go',
        text: 'Dan joins at the back, and Bob is served next. Dan came last, so Dan leaves last.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'First in, first out',
        text: 'Joining and leaving take one step each. Printers and web servers handle their work this way, and breadth-first search does too. Next: what if someone is more urgent than the others?',
      },
    ],
  },
  'heap': {
    example: { algo: 'heap', options: { message: '7, 4, 9, 2, 5, remove, remove' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'The most urgent one first',
        text: 'In an emergency room, the most urgent patient is seen first, not the one who came first. A priority queue does this. Here a small number means urgent. A heap is a tree that keeps the smallest number at the root.',
      },
      {
        label: 'Add', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Climb up',
        text: 'A new number goes in the next free place. 4 is smaller than its parent 7, so they swap places. Now 4 is the root.',
      },
      {
        label: 'Add more', tag: 'Watch', from: 4, to: 8, focus: {},
        title: 'As far as it needs',
        text: '9 may stay where it is. 2 is the smallest number so far, so it climbs all the way to the root. That took only two swaps.',
      },
      {
        label: 'Take the smallest', tag: 'Watch', from: 9, to: 13, focus: {},
        title: 'The root leaves',
        text: 'After adding 5, we take the root, 2. The last number, 5, fills the gap and moves down until no child is smaller.',
      },
      {
        label: 'Once more', tag: 'Watch', from: 14, to: 15, focus: {},
        title: 'Now 4 is next',
        text: 'We take 4, the smallest of what was left. 7 goes to the root and swaps with 5. The rule holds again.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'About 20 steps for a million',
        text: 'A number moves only along one path of the tree, so adding and removing are O(log n). Dijkstra’s algorithm uses this to pick the closest place. Next: finding any word at once.',
      },
    ],
  },
  'hash-table': {
    example: { algo: 'hash-table', options: { size: '7', message: 'Ann, Bob, Cat, Dan, Eve, Max', key: 'Dan' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'The word says where it is',
        text: 'Imagine seven drawers. If the name itself tells you which drawer to open, you never have to search through all of them. A hash table works like this. Its drawers are called buckets.',
      },
      {
        label: 'Do the sum', tag: 'Watch', from: 1, to: 2, focus: {},
        title: 'From a word to a number',
        text: 'A counts 1, B counts 2 and so on. Ann gives 1 + 14 + 14 = 29. We divide by 7, the number of buckets, and 1 is left over. So Ann goes into bucket 1.',
      },
      {
        label: 'Add more', tag: 'Watch', from: 3, to: 6, focus: {},
        title: 'Everyone gets a bucket',
        text: 'Bob goes into bucket 5 and Cat into bucket 3. The same word always gives the same bucket.',
      },
      {
        label: 'Collision', tag: 'Watch', from: 7, to: 12, focus: {},
        title: 'Two in one bucket',
        text: 'Dan has the same sum as Bob, so both belong in bucket 5. This is called a collision. The bucket simply keeps both, one after the other. Max and Cat share a bucket too.',
      },
      {
        label: 'Find', tag: 'Watch', from: 13, to: 15, focus: {},
        title: 'Open just one drawer',
        text: 'Where is Dan? The sum says bucket 5. We compare with Bob, then with Dan: found. The other six buckets were never opened.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Fast for any number of words',
        text: 'With enough buckets, finding a word takes about the same few steps for ten words or for a million. You now know the containers that most algorithms use. Next: recursion and sorting.',
      },
    ],
  },
  'recursion': {
    example: { algo: 'recursion', options: { mode: 'factorial', item: '4' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A box inside a box',
        text: 'Some problems contain a smaller copy of themselves, like a box with a smaller box inside. A recursive function uses this: it calls itself to solve the smaller one first. We work out 4 × 3 × 2 × 1.',
      },
      {
        label: 'Go down', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Ask for a smaller answer',
        text: 'fact(4) needs fact(3), so it asks and waits. fact(3) asks fact(2), and fact(2) asks fact(1). Each call waits for the one below it.',
      },
      {
        label: 'Stop', tag: 'Watch', from: 4, to: 4, focus: {},
        title: 'The simplest case',
        text: 'fact(1) is simply 1. Nobody else has to be asked. This is called the base case, and without it the calls would never stop.',
      },
      {
        label: 'Come back', tag: 'Watch', from: 5, to: 7, focus: {},
        title: 'The answers go up',
        text: 'Now every waiting call can finish: 2 × 1 = 2, then 3 × 2 = 6, then 4 × 6 = 24. The call that started last finishes first, just like a stack.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Two parts to remember',
        text: 'A recursion needs a base case and a step that makes the problem smaller. Choose Fibonacci in the simulator to see calls that branch. Next: sorting, which often uses recursion.',
      },
    ],
  },
  'insertion-sort': {
    example: { algo: 'insertion-sort', options: { message: '7, 3, 9, 4, 6' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'Like cards in your hand',
        text: 'You pick up one card after another and put each into its place among the cards you already hold. Insertion sort does this with numbers. The 7 alone is already sorted.',
      },
      {
        label: 'First number', tag: 'Watch', from: 2, to: 4, focus: {},
        title: 'Make room',
        text: 'Take 3. The 7 is larger, so it moves one place right. 3 goes into the gap.',
      },
      {
        label: 'Nothing to do', tag: 'Watch', from: 5, to: 7, focus: {},
        title: 'Already in place',
        text: 'Take 9. The 7 on its left is not larger, so 9 goes back where it was. One comparison was enough.',
      },
      {
        label: 'A longer way', tag: 'Watch', from: 8, to: 12, focus: {},
        title: 'Past two numbers',
        text: 'Take 4. Both 9 and 7 are larger and move right. 3 is not, so the gap is right there.',
      },
      {
        label: 'Last number', tag: 'Watch', from: 13, to: 17, focus: {},
        title: 'The same steps again',
        text: '6 passes 9 and 7 and stops behind 4. Now all five numbers are sorted.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Simple, but slow for long lists',
        text: 'Every number may have to pass all the others, which makes O(n²). For an almost sorted list it is quick. Next: merge sort, which stays quick for long lists.',
      },
    ],
  },
  'merge-sort': {
    example: { algo: 'merge-sort', options: { message: '38, 27, 43, 3, 9, 82, 10' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Two sorted piles are easy to join',
        text: 'Imagine two sorted piles of cards. To join them you only look at the top cards and take the smaller one each time. Merge sort uses this trick again and again.',
      },
      {
        label: 'Split', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Halves of halves',
        text: 'The list is split in two, then each half again, until a piece has only one number. A single number is always sorted.',
      },
      {
        label: 'First merge', tag: 'Watch', from: 4, to: 8, focus: {},
        title: 'Join single numbers',
        text: '38 and 27 become 27, 38. In the same way 43 and 3 become 3, 43.',
      },
      {
        label: 'Next merge', tag: 'Watch', from: 9, to: 12, focus: {},
        title: 'Join pairs',
        text: 'Now join 27, 38 with 3, 43. We only ever compare the two front numbers: 3 is smaller, then 27, then 38, and 43 is left over.',
      },
      {
        label: 'Other half', tag: 'Watch', from: 13, to: 19, focus: {},
        title: 'The right half does the same',
        text: '9, 82 and 10 are split and merged in the same way. The result is 9, 10, 82.',
      },
      {
        label: 'Last merge', tag: 'Watch', from: 20, to: 26, focus: {},
        title: 'Two sorted halves become one',
        text: 'The last merge takes seven numbers with only six comparisons. The whole list is sorted.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Always O(n log n)',
        text: 'Halving takes about log n levels, and each level looks at every number once. A million numbers need about 20 million steps instead of a trillion. Next: quicksort, which needs no copy of the list.',
      },
    ],
  },
  'quicksort': {
    example: { algo: 'quicksort', options: { mode: 'last', message: '8, 3, 7, 1, 9, 2, 5' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Line up around one person',
        text: 'A teacher picks one student and says: everyone shorter to the left, everyone else to the right. That student is now in the right place. Quicksort does this with numbers.',
      },
      {
        label: 'Pivot', tag: 'Watch', from: 1, to: 1, focus: {},
        title: 'Pick a number',
        text: 'We take the last number, 5, as the pivot. All the others will be compared with it.',
      },
      {
        label: 'Two sides', tag: 'Watch', from: 2, to: 7, focus: {},
        title: 'Smaller ones go left',
        text: '8 stays. 3 is smaller, so it swaps to the left side. 7 stays, 1 goes left, 9 stays and 2 goes left.',
      },
      {
        label: 'In place', tag: 'Watch', from: 8, to: 8, focus: {},
        title: 'The pivot has found its place',
        text: '5 goes between the two sides. Everything on its left is smaller, everything on its right is not. It never moves again.',
      },
      {
        label: 'Each side', tag: 'Watch', from: 9, to: 20, focus: {},
        title: 'The same again, but smaller',
        text: 'The left side 3, 1, 2 gets its own pivot, 2. Then the right side gets 8. A side with one number is done. This is recursion.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Usually the quickest',
        text: 'On average quicksort needs O(n log n) steps and no copy of the list. With a bad pivot it can take O(n²). Next: graphs, which show how things are connected.',
      },
    ],
  },
  graph: {
    example: { algo: 'graph', sample: 'basic' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Things and links',
        text: 'A graph is a drawing of what is linked to what. The things could be cities, people or web pages. The links could be roads, friendships or hyperlinks. Almost every lesson in this course starts from a picture like this one.',
      },
      {
        label: 'Vertices', tag: 'Watch', from: 1, to: 1, focus: {},
        title: 'The things are vertices',
        text: 'Each named shape is a vertex. Many books say node instead: it means the same. This graph has 8 vertices, A to H. Where they are drawn does not matter.',
      },
      {
        label: 'Edges', tag: 'Watch', from: 2, to: 3, focus: {},
        title: 'The links are edges',
        text: 'Each line is an edge and links two vertices. The vertices one edge away are called neighbours: the neighbours of B are A, D and E.',
      },
      {
        label: 'Degree', tag: 'Watch', from: 4, to: 12, focus: {},
        title: 'Count the edges at a vertex',
        text: 'The degree of a vertex is the number of edges that touch it. A has degree 2 and B has degree 3. Add them all up and you get 20, twice the 10 edges, because every edge has two ends.',
      },
      {
        label: 'Path', tag: 'Watch', from: 13, to: 15, focus: { labels: ['A', 'B', 'D', 'G'] },
        title: 'Walk from edge to edge',
        text: 'A path goes from vertex to vertex along the edges. A → B → D → G uses 3 edges, so its length is 3. Finding good paths is what many graph algorithms do.',
      },
      {
        label: 'Cycle', tag: 'Watch', from: 16, to: 16, focus: { labels: ['B', 'D', 'E', 'G'] },
        title: 'Walk in a circle',
        text: 'B → D → G → E → B comes back to where it started. That is a cycle. Algorithms have to notice cycles, or they would walk round forever.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Now you can read a graph',
        text: 'You can get from any vertex to any other, so this graph is connected. Vertex, edge, neighbour, degree, path, cycle and connected: with these words you can follow every graph lesson. Next: the types of graphs.',
      },
    ],
  },
  'graph-types': {
    example: { algo: 'graph-types', sample: 'basic', options: { mode: 'tour' } },
    steps: [
      {
        label: 'No arrows', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'Undirected: both ways',
        text: 'Graphs come in types, and the type decides which algorithms you can use. First question: do the edges have a direction? In an undirected graph they do not. If Ann is a friend of Bob, Bob is a friend of Ann.',
      },
      {
        label: 'Arrows', tag: 'Watch', from: 2, to: 3, focus: {},
        title: 'Directed: one way',
        text: 'In a directed graph every edge is an arrow. Ann follows Bob, but Bob does not follow Ann back. One-way streets and links between web pages are like this.',
      },
      {
        label: 'Weights', tag: 'Watch', from: 4, to: 5, focus: {},
        title: 'Weighted: edges with numbers',
        text: 'In a weighted graph every edge carries a number: minutes, kilometres or money. Home → Shop → School takes 3 + 2 = 5 minutes, less than the direct road with 9. Dijkstra works on graphs like this.',
      },
      {
        label: 'Pieces', tag: 'Watch', from: 6, to: 7, focus: {},
        title: 'Connected or not',
        text: 'A graph is connected when you can get from any vertex to any other. This one falls into two pieces, so it is disconnected. Each piece is called a connected component.',
      },
      {
        label: 'Cycles', tag: 'Watch', from: 8, to: 11, focus: {},
        title: 'Cyclic graphs and DAGs',
        text: 'If some walk returns to its start, the graph is cyclic. A directed graph without any cycle is called a DAG. Plans are DAGs: you wash before you dress, and you never have to go back.',
      },
      {
        label: 'Two groups', tag: 'Watch', from: 12, to: 13, focus: {},
        title: 'Bipartite: two sides',
        text: 'In a bipartite graph the vertices form two groups, and every edge goes from one group to the other. People and the jobs they can do is a typical example.',
      },
      {
        label: 'All pairs', tag: 'Watch', from: 14, to: 15, focus: {},
        title: 'Complete: everyone with everyone',
        text: 'In a complete graph every pair of vertices has an edge. Five teams that all play each other need 5 × 4 / 2 = 10 games.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Types can be combined',
        text: 'The types answer different questions, so one graph can have several. This road map is undirected, weighted, connected and cyclic. Draw your own graph in the simulator and let it tell you the types.',
      },
    ],
  },
  tree: {
    example: { algo: 'tree', sample: 'tree' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A graph without a circle',
        text: 'A tree is a graph that is connected and has no cycle. Folders on a computer, the chapters of a book and a family tree all have this shape.',
      },
      {
        label: 'Is it one?', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Three things to check',
        text: 'Count: 9 vertices and 8 edges, always one edge fewer. Everything is connected. And there is no cycle. So this drawing is a tree.',
      },
      {
        label: 'Root', tag: 'Watch', from: 4, to: 5, focus: { labels: ['A', 'B', 'C', 'D'] },
        title: 'Start at the root',
        text: 'Choose one vertex as the root, here A. Its depth is 0. Its neighbours B, C and D are its children, at depth 1, and A is their parent. Trees in computing grow downwards.',
      },
      {
        label: 'Levels', tag: 'Watch', from: 6, to: 8, focus: {},
        title: 'Parents and children',
        text: 'B is the parent of E and F, D is the parent of G and H, and F is the parent of I. Every vertex except the root has exactly one parent. The numbers show the depth.',
      },
      {
        label: 'Leaves', tag: 'Watch', from: 9, to: 10, focus: {},
        title: 'Leaves and height',
        text: 'Vertices without children are the leaves: C, E, G, H and I. The deepest leaf is I at depth 3, so the height of the tree is 3.',
      },
      {
        label: 'Subtree', tag: 'Watch', from: 11, to: 11, focus: { labels: ['B', 'E', 'F', 'I'] },
        title: 'A tree inside the tree',
        text: 'Take B with everything below it, and you have a smaller tree. This is why many algorithms on trees are short: solve the small trees first, then put the answers together.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Only one way',
        text: 'Between any two vertices of a tree there is exactly one path. Remove any edge and the tree falls apart; add one and you get a cycle. Next: the types of trees.',
      },
    ],
  },
  'tree-types': {
    example: { algo: 'tree-types', sample: 'numbers', options: { mode: 'tour' } },
    steps: [
      {
        label: 'General', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'Any number of children',
        text: 'Trees also come in types. Some rules are about the shape, others about the order of the values. A general tree has no rule at all: here Tech has 3 children, Sales has 2 and Money has none.',
      },
      {
        label: 'Binary', tag: 'Watch', from: 2, to: 3, focus: {},
        title: 'At most two children',
        text: 'In a binary tree every vertex has at most two children: a left one and a right one. Most trees inside programs are binary, because every step is then a simple choice: left or right.',
      },
      {
        label: 'Full, complete', tag: 'Watch', from: 4, to: 7, focus: {},
        title: 'Two words people mix up',
        text: 'Full is about children: two or none, never one. Complete is about levels: each one is filled before the next begins, and the last one from the left. The second tree here is complete but not full, because C has one child.',
      },
      {
        label: 'Perfect', tag: 'Watch', from: 8, to: 9, focus: {},
        title: 'Every level full',
        text: 'In a perfect tree every level is full: 1, 2, 4, 8 and so on. Every level doubles, so 20 levels hold more than a million vertices. That is what makes trees so fast.',
      },
      {
        label: 'Balanced', tag: 'Watch', from: 10, to: 13, focus: {},
        title: 'Low is fast, long is slow',
        text: 'A balanced tree has almost the same height on both sides of every vertex. The opposite is a chain: only 5 vertices, but E is already 4 steps away.',
      },
      {
        label: 'Search tree', tag: 'Watch', from: 14, to: 17, focus: {},
        title: 'Smaller left, larger right',
        text: 'A binary search tree keeps its numbers in order. To find 60: it is larger than 50, go right; smaller than 70, go left; found. Three looks were enough for seven numbers.',
      },
      {
        label: 'Heap', tag: 'Watch', from: 18, to: 19, focus: {},
        title: 'The largest on top',
        text: 'In a heap no parent is smaller than its children, so the largest number is always at the root. A heap can also keep the smallest on top. That is how Dijkstra always finds the nearest place quickly.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'You are ready to search',
        text: 'One tree can have several types: this one is binary, full, complete, perfect, balanced and a search tree. You now know graphs and trees. Next: breadth-first search, the first algorithm that walks through them.',
      },
    ],
  },
  'binary': {
    example: { algo: 'binary', options: { message: 'M' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'Only zeros and ones',
        text: 'A computer knows only 0 and 1, like a lamp that is off or on. Eight of them together make a byte. Even the letter M is stored as a number: 77.',
      },
      {
        label: 'Large places', tag: 'Watch', from: 2, to: 5, focus: {},
        title: 'Does it fit?',
        text: 'We go from left to right. 128 does not fit into 77: write 0. 64 fits: write 1, and 13 is left. 32 and 16 are too large for 13.',
      },
      {
        label: 'Small places', tag: 'Watch', from: 6, to: 9, focus: {},
        title: 'Use up what is left',
        text: '8 fits, 4 fits, 2 does not and 1 fits. Nothing is left.',
      },
      {
        label: 'Check', tag: 'Watch', from: 10, to: 10, focus: {},
        title: 'Add it up again',
        text: 'The places with a 1 are 64, 8, 4 and 1. Together they make 77, so the byte is 01001101.',
      },
      {
        label: 'Hex', tag: 'Watch', from: 11, to: 12, focus: {},
        title: 'Shorter to write',
        text: 'Four bits become one sign. 0100 is 4. 1101 is 13, and hex writes 13 as D. So M is 4D.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Three ways to write one byte',
        text: '77, 01001101 and 4D mean the same. A byte goes from 0 to 255, in hex from 00 to FF. You will see hex in many of the coming lessons. Next: remainders, which every cipher uses.',
      },
    ],
  },
  'modulo': {
    example: { algo: 'modulo', options: { mode: 'remainder', size: '12', message: '29' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'What is left over',
        text: 'You share 29 sweets among 12 children. Everyone gets 2, and 5 are left over. This 5 is the remainder. We write 29 mod 12 = 5.',
      },
      {
        label: 'Rows', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Count like a clock',
        text: 'Count in rows of 12. When a row is full, the counting starts again on the left, just as a clock starts again after 12 hours.',
      },
      {
        label: 'Remainder', tag: 'Watch', from: 4, to: 4, focus: {},
        title: 'Look at the column',
        text: '29 is in column 5. The column is the remainder. The two full rows above do not matter.',
      },
      {
        label: 'Same column', tag: 'Watch', from: 5, to: 5, focus: {},
        title: 'Different numbers, same remainder',
        text: '5, 17 and 29 are all in this column. Add 12 as often as you like: you stay in it.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Numbers that go round',
        text: 'Remainders never leave their range, so ciphers count with them. Choose “Primes up to 50” in the simulator to see the numbers that nothing divides: RSA needs them. Next: the Caesar cipher, your first secret message.',
      },
    ],
  },
  'data-points': {
    example: { algo: 'data-points', options: { k: '3', points: '6 6' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Describe it with numbers',
        text: 'How would you explain a lemon to someone who cannot see or taste? With numbers. We give each fruit two: how large and how sweet it is. These are its features.',
      },
      {
        label: 'Points', tag: 'Watch', from: 1, to: 2, focus: {},
        title: 'Numbers become a place',
        text: 'The first number says how far to the right, the second how far up. A small sour lemon lands at the lower left, a large sweet apple at the upper right.',
      },
      {
        label: 'Pattern', tag: 'Watch', from: 3, to: 3, focus: {},
        title: 'Similar things are close',
        text: 'Look at all the fruits together. The lemons and the apples form two groups, although nobody told the computer about groups.',
      },
      {
        label: 'New fruit', tag: 'Watch', from: 4, to: 7, focus: {},
        title: 'Ask the neighbours',
        text: 'A new fruit appears between the groups. We look for its three nearest points: first a lemon, then an apple, then another apple.',
      },
      {
        label: 'Vote', tag: 'Watch', from: 8, to: 8, focus: {},
        title: 'Most votes win',
        text: 'Two of the three say apple. So the computer answers apple. If it had asked only the nearest one, it would have said lemon.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Examples as points',
        text: 'Turning things into numbers is the first step of all machine learning. Next: how a model improves with every mistake.',
      },
    ],
  },
  'learning': {
    example: { algo: 'learning', options: { rate: 'good' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'Learn like throwing a ball',
        text: 'You throw a ball, see that it falls short, and throw a little harder. A machine learns in the same way. Here it should learn the price of a taxi ride from three examples.',
      },
      {
        label: 'First mistake', tag: 'Watch', from: 2, to: 3, focus: {},
        title: 'Guess and compare',
        text: 'For 1 km the model says 0.5, but the right price is 3. The guess is too low, so the number w goes up a little.',
      },
      {
        label: 'More examples', tag: 'Watch', from: 4, to: 7, focus: {},
        title: 'Every mistake helps',
        text: 'The next two trips are also guessed too low. Each time w goes up, and the line turns towards the points.',
      },
      {
        label: 'Second round', tag: 'Watch', from: 8, to: 13, focus: {},
        title: 'Smaller and smaller',
        text: 'The same three trips again. The mistakes are tiny now, so the corrections are tiny too. w is almost 3.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Guess, measure, correct',
        text: 'The model can now guess the price of a trip it has never seen. In the simulator, choose corrections that are too large and watch the mistakes grow. Next: k-means, which finds groups without any right answers.',
      },
    ],
  },
  bfs: {
    example: { algo: 'bfs', sample: 'basic' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Explore in rings',
        text: 'Breadth-first search starts at one vertex and spreads out like a ripple: first everything one edge away, then two edges away, and so on. A queue keeps the order fair: whoever was found first is explored first.',
      },
      {
        label: 'Ring one', tag: 'Watch', from: 0, to: 3, focus: { labels: ['A', 'B', 'C'] },
        title: 'Start at A',
        text: 'A goes into the queue at distance 0. Taking it out, BFS finds its neighbours B and C, gives them distance 1, and puts them at the back of the queue.',
      },
      {
        label: 'Ring two', tag: 'Watch', from: 4, to: 9, focus: { labels: ['B', 'C', 'D', 'E', 'F'] },
        title: 'One ring further',
        text: 'B and C leave the queue in the order they arrived. Their new neighbours D, E and F get distance 2. When C finds E again, BFS skips it: E already has a distance.',
      },
      {
        label: 'Ring three', tag: 'Watch', from: 10, to: 19, focus: { labels: ['D', 'E', 'F', 'G', 'H'] },
        title: 'Never visit twice',
        text: 'The outer ring, G and H, gets distance 3. Most checks now find vertices that were already discovered, and BFS simply skips them. That is why it never loops forever.',
      },
      {
        label: 'Target', tag: 'Watch', from: 20, to: 21, focus: { labels: ['G', 'H'] },
        title: 'Reach the target',
        text: 'H comes out of the queue and it is the target, so BFS stops. Because rings are explored in order, no shorter way to H can still be waiting.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Read the path back',
        text: 'Each vertex remembered who found it. Following those parents back from H gives A → C → F → H: the route with the fewest edges.',
      },
    ],
  },

  dijkstra: {
    example: { algo: 'dijkstra', sample: 'map' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Cheapest first',
        text: 'Dijkstra finds the cheapest route when roads have different lengths. Every place gets a best-known cost, ∞ at first, and the algorithm always settles the cheapest unsettled place next.',
      },
      {
        label: 'First move', tag: 'Watch', from: 1, to: 4, focus: { labels: ['A', 'B', 'C', 'D'] },
        title: 'Settle A, update its neighbours',
        text: 'A costs 0, so it is settled first. Each road out of A offers a cheaper cost to a neighbour: B and C become 5, D becomes 7. This update is called relaxing an edge.',
      },
      {
        label: 'Keep or relax', tag: 'Watch', from: 5, to: 10, focus: { labels: ['B', 'C', 'D', 'E', 'F'] },
        title: 'Only better offers win',
        text: 'B and C are settled next. Going to D through them would cost 10, worse than the 7 D already has, so D keeps its value. E and F get their first real costs.',
      },
      {
        label: 'Middle', tag: 'Watch', from: 11, to: 17, focus: { labels: ['D', 'E', 'G'] },
        title: 'Settled means final',
        text: 'D is settled at 7 and offers G a cost of 12. Once a place is settled its cost never changes again: every other route to it is already at least as expensive.',
      },
      {
        label: 'Better route', tag: 'Watch', from: 18, to: 24, focus: { labels: ['F', 'G', 'H', 'I'] },
        title: 'A cheaper way appears',
        text: 'Through F, H costs 17. Then G is settled and offers H a cost of 16, so H switches to the cheaper route. I gets its first cost, 17.',
      },
      {
        label: 'Target', tag: 'Watch', from: 25, to: 29, focus: { labels: ['H', 'I'] },
        title: 'Stop at the target',
        text: 'H is settled at 16, then I at 17. I is the target, so Dijkstra stops: its cost can no longer improve.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'The cheapest route',
        text: 'Following the remembered parents back from I gives A → D → G → I with total cost 17. With no negative road lengths, Dijkstra’s answer is always the cheapest.',
      },
    ],
  },

  caesar: {
    example: { algo: 'caesar', options: { mode: 'encrypt', shift: 3, message: 'HI ZOE!' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Shift every letter',
        text: 'The Caesar cipher hides a message by moving each letter the same number of places along the alphabet. With a shift of 3, A becomes D, B becomes E, and so on.',
      },
      {
        label: 'Letters', tag: 'Watch', from: 1, to: 2, focus: { cols: [0, 1] },
        title: 'H and I move by 3',
        text: 'Number the letters from A = 0. H is 7, and 7 + 3 = 10, which is K. I is 8, and 8 + 3 = 11, which is L.',
      },
      {
        label: 'Not a letter', tag: 'Watch', from: 3, to: 3, focus: { cols: [1, 2, 3] },
        title: 'Spaces stay as they are',
        text: 'The cipher only moves A to Z. A space, a digit or a punctuation mark is copied unchanged, which already leaks where the words break.',
      },
      {
        label: 'Wrap around', tag: 'Watch', from: 4, to: 4, focus: { cols: [2, 3, 4] },
        title: 'Z wraps back to the start',
        text: 'Z is 25, and 25 + 3 = 28 runs past the end of the alphabet. Counting modulo 26 wraps it round: 28 mod 26 = 2, which is C.',
      },
      {
        label: 'The rest', tag: 'Watch', from: 5, to: 7, focus: { cols: [4, 5, 6] },
        title: 'Finish the message',
        text: 'O becomes R and E becomes H. The exclamation mark is copied, just like the space.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Easy to read, easy to break',
        text: '"HI ZOE!" became "KL CRH!". Anyone who knows the shift can move each letter back, and there are only 25 shifts to try, so this is a puzzle, not protection.',
      },
    ],
  },
  dfs: {
    example: { algo: 'dfs', sample: 'basic' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Go deep first',
        text: 'Depth-first search follows one road as far as it can before trying another, like exploring a maze with one hand on the wall. A stack (here, the chain of calls) remembers the way back.',
      },
      {
        label: 'Dive', tag: 'Watch', from: 1, to: 8, focus: { labels: ['A', 'B', 'D', 'G', 'E'] },
        title: 'Keep going deeper',
        text: 'From A, DFS takes the first new neighbour, B, then D, then G, then E, without looking at the other choices yet. Each vertex gets a discovery time: 1, 2, 3, 4, 5.',
      },
      {
        label: 'Back edges', tag: 'Watch', from: 9, to: 12, focus: { labels: ['A', 'B', 'E', 'C'] },
        title: 'Edges that point backwards',
        text: 'E leads back to B, which is still on the current path. That back edge closes a cycle. C → A is another one. Spotting back edges is how DFS finds cycles.',
      },
      {
        label: 'Target', tag: 'Watch', from: 13, to: 16, focus: { labels: ['C', 'F', 'H'] },
        title: 'Reach H',
        text: 'The dive continues through F and finally reaches H, the target, at discovery time 8.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'A path, not the shortest',
        text: 'The call stack is the route A → B → D → G → E → C → F → H. DFS always finds a way when one exists, but unlike BFS it does not promise the shortest one.',
      },
    ],
  },

  cycle: {
    example: { algo: 'cycle', sample: 'cycle' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Three colours',
        text: 'Cycle detection runs a depth-first search and colours every vertex: white means not visited yet, grey means on the current path, black means finished. Reaching a grey vertex again means you walked in a circle.',
      },
      {
        label: 'Walk', tag: 'Watch', from: 1, to: 7, focus: { labels: ['A', 'B', 'C', 'D'] },
        title: 'Grow the current path',
        text: 'A, B, C and D turn grey one after another. Grey vertices are exactly the path the search is standing on right now.',
      },
      {
        label: 'Further', tag: 'Watch', from: 8, to: 11, focus: { labels: ['D', 'E', 'F'] },
        title: 'Still nothing repeated',
        text: 'E and F join the path. Every neighbour so far was white, so no circle has closed yet.',
      },
      {
        label: 'Found it', tag: 'Watch', from: 12, to: 12, focus: { labels: ['B', 'F'] },
        title: 'An edge back to grey',
        text: 'F has an edge to B, and B is grey: it is still on the current path. Following that edge would walk in a circle, so the graph has a cycle.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'The cycle',
        text: 'The cycle is B → C → D → E → F → B. Dependency checkers use the same test to refuse a set of tasks that wait on each other in a loop.',
      },
    ],
  },

  astar: {
    example: { demo: 'astar.gps' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Cost so far plus a guess',
        text: 'A* is Dijkstra with a sense of direction. Each place gets g, the cost to reach it, and h, a straight-line guess of the distance still left. It always explores the place with the smallest g + h first.',
      },
      {
        label: 'Leave home', tag: 'Watch', from: 1, to: 7, focus: { labels: ['Home', 'Fort', 'Lake', 'Gym', 'Pier', 'Lib', 'Mall'] },
        title: 'Every road out of Home',
        text: 'Home is taken first. Its six neighbours all get a cost so far, g = 4 or 5. Their guesses h are different, because some lie towards Work and some away from it.',
      },
      {
        label: 'Head for work', tag: 'Watch', from: 8, to: 14, focus: { labels: ['Lib', 'Mall', 'Stn', 'Univ', 'Hosp', 'Park'] },
        title: 'Look where the goal is',
        text: 'Lib and Mall have the smallest g + h, so they come next. Fort, Lake, Gym and Pier are never taken: their guesses say they lead away from Work.',
      },
      {
        label: 'Arrive', tag: 'Watch', from: 15, to: 21, focus: { labels: ['Univ', 'Bank', 'Work'] },
        title: 'Reach Work',
        text: 'Univ offers Work a cost of 12. When Work is taken from the open set its g + h is the smallest left, so no cheaper route can still be waiting.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Optimal, with less searching',
        text: 'The route is Home → Lib → Univ → Work, cost 12. Because the straight-line guess never overestimates, the route is the cheapest, found after taking only 5 of the 16 places.',
      },
    ],
  },

  greedy: {
    example: { algo: 'greedy', sample: 'trap' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Only look ahead',
        text: 'Greedy best-first search uses only the guess h, the straight-line distance to the goal D. It forgets what the road so far has cost and always moves to whatever looks closest.',
      },
      {
        label: 'First choice', tag: 'Watch', from: 1, to: 3, focus: { labels: ['A', 'B', 'E'] },
        title: 'Two options from A',
        text: 'From A, both B and E become candidates. B looks closer to D (h = 8.8 against 9.8), so greedy picks B.',
      },
      {
        label: 'Rush', tag: 'Watch', from: 4, to: 8, focus: { labels: ['B', 'C', 'D'] },
        title: 'Straight at the goal',
        text: 'C looks even closer, then D itself. Greedy reaches the goal after very few steps, which is what makes it fast.',
      },
      {
        label: 'The trap', tag: 'Watch', from: 9, to: 9, focus: { labels: ['A', 'B', 'C', 'D', 'E', 'F'] },
        title: 'Fast, but not cheapest',
        text: 'The last road, C → D, is long: it costs 14. The route through E and F looked worse at the start but costs less in total. Greedy never checked.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Compare with A*',
        text: 'Greedy found A → B → C → D with cost 22, while the best route costs 16. Adding the cost so far to the guess, as A* does, is what fixes this.',
      },
    ],
  },

  maxflow: {
    example: { demo: 'maxflow.water' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'How much can get through?',
        text: 'Water flows from the reservoir (Res) through pipes to the town (Use). Each pipe has a capacity. Maximum flow finds the most water that can arrive per hour. Labels read flow / capacity.',
      },
      {
        label: 'First path', tag: 'Watch', from: 1, to: 3, focus: { labels: ['Res', 'P1', 'DA', 'Use'] },
        title: 'Find a path and fill it',
        text: 'The search finds a path from Res to Use with spare room in every pipe. The narrowest pipe on it, 15, is the bottleneck, so 15 units are pushed along the whole path.',
      },
      {
        label: 'More paths', tag: 'Watch', from: 4, to: 9, focus: { labels: ['Res', 'P1', 'P2', 'Tnk', 'DA', 'DC', 'Use'] },
        title: 'Repeat while room is left',
        text: 'A second path through P2 carries 12 more, and a third through the tank carries 5. Each time, the flow grows by the bottleneck of the path.',
      },
      {
        label: 'Fill up', tag: 'Watch', from: 10, to: 15, focus: { labels: ['P1', 'P2', 'Tnk', 'DB', 'Use'] },
        title: 'Through the tank',
        text: 'Two more paths through the tank and DB add 10 and 8. The total is now 50.',
      },
      {
        label: 'No more room', tag: 'Watch', from: 16, to: 17, focus: {},
        title: 'Nothing gets through',
        text: 'The search can no longer reach Use: every way there passes a full pipe. The flow of 50 is the maximum.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'The bottleneck pipes',
        text: 'The full pipes P2→DC, DA→Use and DB→Use form a minimum cut, and their capacities add up to exactly 50. To get more water to town, one of those pipes has to grow.',
      },
    ],
  },

  vdp: {
    example: { algo: 'vdp', sample: 'hub' },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Routes that share nothing',
        text: 'How many routes from S to T exist that never use the same stop twice? Backup network links and safe evacuation routes ask exactly this. The trick is to turn it into a maximum-flow problem.',
      },
      {
        label: 'Split', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Split every stop in two',
        text: 'Each stop becomes an entrance and an exit joined by a link of capacity 1. Now at most one route can pass through any stop, and every road also gets capacity 1.',
      },
      {
        label: 'Route one', tag: 'Watch', from: 4, to: 6, focus: {},
        title: 'Send one unit',
        text: 'Max flow finds a path S → A → D → F → T and pushes one unit along it. That unit is the first route.',
      },
      {
        label: 'Route two', tag: 'Watch', from: 7, to: 9, focus: {},
        title: 'And another',
        text: 'A second unit goes S → C → E → H → T, using none of the first route\u2019s stops.',
      },
      {
        label: 'Stop', tag: 'Watch', from: 10, to: 11, focus: {},
        title: 'No third route',
        text: 'No further path is left in the network, so the maximum flow is 2. Since each stop lets only one unit through, that is the number of separate routes.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Back on the map',
        text: 'Joining each split stop again shows 2 routes in 2 colours. Menger\u2019s theorem says no larger set exists: some 2 stops would cut every route.',
      },
    ],
  },

  queens: {
    example: { algo: 'queens', options: { size: '4' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Try, and undo when stuck',
        text: 'Place 4 queens on a 4 × 4 board so that none can capture another. Backtracking places one queen per row, and when a row has no safe square it goes back and moves an earlier queen.',
      },
      {
        label: 'First tries', tag: 'Watch', from: 1, to: 8, focus: {},
        title: 'Safe, safe, then stuck',
        text: 'A queen goes on a4 and another on c3. In row 2 every square is attacked by one of them, along a column or a diagonal.',
      },
      {
        label: 'Backtrack', tag: 'Watch', from: 9, to: 19, focus: {},
        title: 'Go back one row',
        text: 'The queen on c3 is removed and tried on d3 instead. That leads one row further, to b2, but row 1 is a dead end too.',
      },
      {
        label: 'Further back', tag: 'Watch', from: 20, to: 25, focus: {},
        title: 'The first queen moves',
        text: 'Every choice under a4 has failed, so even the first queen has to move. Backtracking can undo any number of rows.',
      },
      {
        label: 'Solve', tag: 'Watch', from: 26, to: 34, focus: {},
        title: 'Start again from b4',
        text: 'With the first queen on b4, the rows fill quickly: d3, a2, and finally c1.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Solved',
        text: 'Four queens, none attacking another, after trying 26 squares and backtracking 4 times. Sudoku solvers and timetable planners search the same way.',
      },
    ],
  },

  tsp: {
    example: { algo: 'tsp', sample: 'cities', options: { method: '2opt' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Visit every city once',
        text: 'The travelling salesman wants the shortest round trip through every city. Trying every order takes far too long as cities grow, so here a quick rule builds a tour and a second rule improves it.',
      },
      {
        label: 'Nearest', tag: 'Watch', from: 1, to: 7, focus: {},
        title: 'Always the closest next',
        text: 'Starting at A, the tour always drives to the nearest city not visited yet: B, D, C, F, G, E, then back to A. Quick, and the tour costs 44.',
      },
      {
        label: 'First swap', tag: 'Watch', from: 8, to: 9, focus: {},
        title: 'Uncross two roads',
        text: 'The 2-opt rule removes two roads and reconnects the tour the other way round. Swapping B–D and E–A for B–E and D–A saves 2: the tour now costs 42.',
      },
      {
        label: 'Second swap', tag: 'Watch', from: 10, to: 11, focus: {},
        title: 'Another improvement',
        text: 'Another swap saves 3 more. The tour now costs 39.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Good, not guaranteed best',
        text: 'No single swap makes the tour shorter any more: it is 2-optimal. Delivery planners use this kind of quick improvement every day, accepting a very good tour instead of the perfect one.',
      },
    ],
  },

  vigenere: {
    example: { algo: 'vigenere', options: { mode: 'encrypt', message: 'Attack at dawn!', key: 'LEMON' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A different shift per letter',
        text: 'The Vigenère cipher writes a key word, here LEMON, under the message and repeats it. Each key letter is its own Caesar shift: L moves a letter by 11, E by 4, and so on.',
      },
      {
        label: 'First word', tag: 'Watch', from: 1, to: 6, focus: { cols: [0, 1, 2, 3, 4, 5] },
        title: 'Same letter, different result',
        text: 'A shifted by L becomes L. Both t\u2019s in "Attack" turn into different letters, x and f, because they sit under different key letters.',
      },
      {
        label: 'Spaces', tag: 'Watch', from: 7, to: 10, focus: { cols: [5, 6, 7, 8, 9] },
        title: 'Spaces are copied',
        text: 'The space is copied unchanged and the key does not move on for it. "at" becomes "ef".',
      },
      {
        label: 'Last word', tag: 'Watch', from: 11, to: 15, focus: { cols: [10, 11, 12, 13, 14] },
        title: 'The key repeats',
        text: 'After N the key starts again at L. "dawn" becomes "rnhr", and the exclamation mark is copied.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Harder, but still breakable',
        text: '"Attack at dawn!" became "Lxfopv ef rnhr!". Letter counts no longer give it away at once, but once the key length is guessed, each position is a plain Caesar cipher.',
      },
    ],
  },

  xor: {
    example: { algo: 'xor', options: { mode: 'encrypt', message: 'Hi' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Flip bits with a key',
        text: 'Computers store "Hi" as bits. XOR compares a message bit with a key bit: equal bits give 0, different bits give 1. Doing it twice with the same key gives the message back.',
      },
      {
        label: 'First byte', tag: 'Watch', from: 1, to: 8, focus: { cols: [0, 1, 2, 3, 4, 5, 6, 7] },
        title: 'H, bit by bit',
        text: 'The eight bits of H meet eight bits of the random pad. Wherever the key bit is 1, the message bit flips; where it is 0, it stays.',
      },
      {
        label: 'Second byte', tag: 'Watch', from: 9, to: 16, focus: { cols: [8, 9, 10, 11, 12, 13, 14, 15] },
        title: 'Then i',
        text: 'The next eight key bits scramble the letter i the same way. Without the pad, every result is equally likely.',
      },
      {
        label: 'Ciphertext', tag: 'Watch', from: 17, to: 17, focus: {},
        title: 'Written in hex',
        text: 'The result bits are grouped into bytes and shown in hexadecimal. This is the ciphertext.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Perfect, if the pad is used once',
        text: 'With a truly random pad as long as the message, used only once, XOR cannot be broken. Reuse the pad for a second message and XORing the two ciphertexts cancels it out.',
      },
    ],
  },

  rsa: {
    example: { algo: 'rsa', options: { mode: 'number', exponent: 'auto', p: '61', q: '53', message: '65' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A lock anyone can close',
        text: 'RSA gives everyone a public key to lock a message, but only the private key opens it. With small primes every number fits on screen.',
      },
      {
        label: 'Primes', tag: 'Watch', from: 0, to: 2, focus: { labels: ['p', 'q', 'n'] },
        title: 'Two primes make n',
        text: 'p = 61 and q = 53 are prime. Their product n = 3233 is public. Splitting n back into p and q is what an attacker would need to do.',
      },
      {
        label: '\u03c6(n) and e', tag: 'Watch', from: 3, to: 4, focus: { labels: ['\u03c6(n)', 'e'] },
        title: 'The secret count and the public exponent',
        text: '\u03c6(n) = 60 \u00d7 52 = 3120 needs p and q. 65537 is too big here, so e = 17, which shares no factor with 3120. The public key is (3233, 17).',
      },
      {
        label: 'Find d', tag: 'Watch', from: 5, to: 10, focus: { labels: ['e', '\u03c6(n)', 'd'] },
        title: 'd undoes e',
        text: 'The extended Euclidean algorithm divides 3120 by 17, then by each remainder, until the remainder is 1. The t it tracks is \u2212367, and adding 3120 gives d = 2753.',
      },
      {
        label: 'Encrypt', tag: 'Watch', from: 11, to: 17, focus: { labels: ['m', 'e', 'c'] },
        title: 'Square and multiply',
        text: 'e = 17 is 10001 in binary. For each bit, square the running value; for a 1 bit, also multiply by m. Five rounds turn m = 65 into c = 2790.',
      },
      {
        label: 'Decrypt', tag: 'Watch', from: 18, to: 30, focus: { labels: ['c', 'd', 'decrypted'] },
        title: 'The private key opens it',
        text: 'd = 2753 has 12 bits, so decrypting takes 12 rounds of the same squaring and multiplying, this time mod 3233 with c.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Back to 65',
        text: 'c^d mod n gives 65 again, because e \u00d7 d leaves remainder 1 mod \u03c6(n). Real RSA uses primes hundreds of digits long and random padding; this is only for learning.',
      },
    ],
  },
  'diffie-hellman': {
    example: { algo: 'diffie-hellman', options: { mode: 'exchange', p: '23', g: '5', a: '6', b: '15', e: '13' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 2, focus: {},
        title: 'Mix paint in public',
        text: 'Alice and Bob each mix a secret colour into a shared one, swap the mixtures, and add their secret again. Both reach the same brown, but Eve cannot un-mix what she saw.',
      },
      {
        label: 'Set up', tag: 'Watch', from: 3, to: 5, focus: { labels: ["Alice's secret", 'Public numbers', "Bob's secret"] },
        title: 'Public numbers, private secrets',
        text: 'Everyone knows p = 23 and g = 5. Only Alice knows a = 6, and only Bob knows b = 15.',
      },
      {
        label: 'Send A', tag: 'Watch', from: 6, to: 10, focus: { labels: ['Alice sends', 'A crosses'] },
        title: 'Alice sends A',
        text: 'Alice raises 5 to her secret: 5^6 mod 23 = 8. She sends A = 8 to Bob, and Eve writes it down.',
      },
      {
        label: 'Send B', tag: 'Watch', from: 11, to: 16, focus: { labels: ['Bob sends', 'B crosses'] },
        title: 'Bob sends B',
        text: 'Bob does the same with his secret: 5^15 mod 23 = 19. B = 19 goes to Alice, and Eve writes it down too.',
      },
      {
        label: 'The key', tag: 'Watch', from: 17, to: 24, focus: { labels: ["Alice's key", "Bob's key"] },
        title: 'Two sums, one key',
        text: 'Alice computes 19^6 mod 23 and Bob computes 8^15 mod 23. Both get 2, and the key never crossed the channel.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'What Eve is missing',
        text: 'Eve has p, g, A and B, but no secret. With a huge prime she cannot find one. If she can swap messages, though, she can fool both sides: run the man-in-the-middle mode in the simulator to see it.',
      },
    ],
  },
  signatures: {
    example: { algo: 'signatures', options: { mode: 'tamper', message: 'Pay Bob 10 euros', message2: 'Pay Bob 90 euros', p: '61', q: '53' } },
    steps: [
      {
        label: 'Two keys', tag: 'Concept', from: 0, to: 2, focus: {},
        title: 'One key signs, the other checks',
        text: 'Alice keeps the private key d = 2753 and publishes n = 3233 and e = 17. She wants Bob to be sure that "Pay Bob 10 euros" comes from her.',
      },
      {
        label: 'Hash', tag: 'Watch', from: 3, to: 4, focus: { labels: ['Message', "Alice's hash"] },
        title: 'A fingerprint of the message',
        text: 'SHA-256 turns the message into 256 bits. The demo key is tiny, so the fingerprint is shrunk to its remainder mod 3233, which is 280.',
      },
      {
        label: 'Sign', tag: 'Watch', from: 5, to: 17, focus: { labels: ['Signature', "Alice's hash"] },
        title: 'Lock the hash with the private key',
        text: 'Alice computes 280^2753 mod 3233 by square and multiply. The result, 2201, is the signature.',
      },
      {
        label: 'Tamper', tag: 'Watch', from: 18, to: 22, focus: { labels: ['Eve changes it', 'Message arrives', 'Signature arrives'] },
        title: 'Eve changes one digit',
        text: 'Eve turns 10 euros into 90. She cannot make a new signature without d, so she has to pass on the old one.',
      },
      {
        label: 'Check', tag: 'Watch', from: 23, to: 30, focus: { labels: ["Bob's own hash", 'Hash from signature'] },
        title: 'Bob compares two hashes',
        text: 'The message Bob received hashes to 800. Opening the signature with the public key gives 280. They differ.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Rejected',
        text: 'The signature fits the message Alice wrote, not the one that arrived. Anyone can make this check, but only Alice can sign. Real signatures use far bigger keys and the whole hash.',
      },
    ],
  },
  aes: {
    example: { algo: 'aes', options: { mode: 'encrypt', rounds: 'grouped', message: 'Meet me at eight', key: 'my secret key 16' } },
    steps: [
      {
        label: 'The grid', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'Sixteen bytes in a square',
        text: 'AES works on 16 bytes at a time. "Meet me at eight" is exactly 16 bytes, written into a 4 by 4 grid column by column. The key gets a grid too.',
      },
      {
        label: 'Round keys', tag: 'Watch', from: 2, to: 7, focus: {},
        title: 'One key becomes eleven',
        text: 'Each round needs its own key. Rotating, a table lookup and XOR turn the 16-byte key into 11 round keys.',
      },
      {
        label: 'SubBytes', tag: 'Watch', from: 8, to: 9, focus: {},
        title: 'Add the key, then swap bytes',
        text: 'First the block is XORed with round key 0. Then round 1 begins: SubBytes replaces every byte through a fixed table, the S-box.',
      },
      {
        label: 'ShiftRows', tag: 'Watch', from: 9, to: 10, focus: {},
        title: 'Slide the rows',
        text: 'The top row stays. The others move one, two and three places to the left, so every column gets bytes from all four columns.',
      },
      {
        label: 'MixColumns', tag: 'Watch', from: 11, to: 12, focus: {},
        title: 'Blend each column',
        text: 'Each new byte now depends on all four bytes of its column. Then the round key is XORed in, and round 1 is done.',
      },
      {
        label: 'Ten rounds', tag: 'Watch', from: 13, to: 47, focus: {},
        title: 'Repeat ten times',
        text: 'The same four operations run again and again. After two rounds every byte depends on the whole block. Round 10 skips MixColumns.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Noise, unless you have the key',
        text: 'The ciphertext is 7f16dba6\u2026 With the key, every step can be undone in reverse. Real programs also use a mode such as GCM, because messages are longer than one block.',
      },
    ],
  },
  merkle: {
    example: { algo: 'merkle', options: { mode: 'prove', item: '3', message: 'Ann, Bob, Cat, Dan, Eve, Fay, Gus, Hal' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'One hash for a whole list',
        text: 'Eight names are at the bottom. The goal is one short hash that stands for all of them, and a quick way to prove that a name is on the list.',
      },
      {
        label: 'Leaves', tag: 'Watch', from: 1, to: 8, focus: {},
        title: 'Hash every item',
        text: 'Each name goes through SHA-256. The boxes show the first eight hex digits; point at one to see the whole hash.',
      },
      {
        label: 'Up to the root', tag: 'Watch', from: 9, to: 16, focus: {},
        title: 'Join neighbours, hash again',
        text: 'Two neighbouring hashes become one, level by level: eight, four, two, one. The last hash is the root, and only the root is published.',
      },
      {
        label: 'The proof', tag: 'Watch', from: 17, to: 17, focus: {},
        title: 'Three hashes are enough',
        text: 'To prove that Cat is on the list, give the hash next to the path on every level. That is three hashes for eight names.',
      },
      {
        label: 'Check it', tag: 'Watch', from: 18, to: 22, focus: {},
        title: 'Climb back to the root',
        text: 'Hash Cat, join the three proof hashes one after another, and compare with the published root. They are equal, so Cat is on the list.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Small proofs, big sets',
        text: 'A million items need a proof of only 20 hashes. And if anyone changes an item, every hash above it changes too: try the change mode in the simulator.',
      },
    ],
  },
  kmeans: {
    example: { algo: 'kmeans', options: { data: 'blobs', k: '3', init: 'plusplus', seed: '1' } },
    steps: [
      {
        label: 'The points', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Points without names',
        text: 'Here are 24 points. You see three groups at once, but the computer only has numbers. K-means will find the groups by itself.',
      },
      {
        label: 'First centres', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Place three centres',
        text: 'k-means++ puts the first centre on a random point and prefers faraway points for the others, so they do not start side by side.',
      },
      {
        label: 'Assign', tag: 'Watch', from: 4, to: 27, focus: {},
        title: 'Join the nearest centre',
        text: 'Every point measures its distance to all three centres and joins the nearest. The number in the dot is its cluster.',
      },
      {
        label: 'Move', tag: 'Watch', from: 28, to: 28, focus: {},
        title: 'Centres move to the middle',
        text: 'Each centre moves to the mean of its points. The total squared distance drops, and it can never go up.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Repeat until nothing changes',
        text: 'When no point changes its cluster, k-means stops. In the simulator, try random centres with other seeds: some starts lead to a poor split that k-means cannot escape.',
      },
    ],
  },
  perceptron: {
    example: { algo: 'perceptron', options: { mode: 'perceptron', data: 'separable' } },
    steps: [
      {
        label: 'The task', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'One line, two groups',
        text: 'Some points are marked + and some −. The perceptron must find a straight line between them. It starts with all weights at zero, so there is no line yet.',
      },
      {
        label: 'First mistakes', tag: 'Watch', from: 2, to: 11, focus: {},
        title: 'Learn from being wrong',
        text: 'It checks one point at a time. When the sign of the score is wrong, it adds the point to the weights, or subtracts it, and the line moves. When it is right, nothing changes.',
      },
      {
        label: 'Pass by pass', tag: 'Watch', from: 12, to: 41, focus: {},
        title: 'Again, until no mistakes',
        text: 'It goes through all points again and again. The diamond shows the + side of the line. Each correction helps with one point and can upset another.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'A line that works',
        text: 'A whole pass without mistakes means it is finished. In the simulator, try the crosswise corners, where no line works, and the gradient descent mode with a learning rate that is too large.',
      },
    ],
  },
  minimax: {
    example: { algo: 'minimax', options: { mode: 'alphabeta', data: 'win' } },
    steps: [
      {
        label: 'The position', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'X to move, four squares free',
        text: 'O threatens to win in the middle row. The boxes are all the positions that can still happen, one row for each move.',
      },
      {
        label: 'Look ahead', tag: 'Watch', from: 2, to: 8, focus: {},
        title: 'Follow a move to the end',
        text: 'X tries square 5 first. Then O answers, then X again, until someone wins or the board is full. A win for X scores +1, a draw 0 and a win for O −1.',
      },
      {
        label: 'Scores go up', tag: 'Watch', from: 9, to: 29, focus: {},
        title: 'Everyone plays their best',
        text: 'On the way back, X keeps the highest score and O the lowest. Dashed boxes are skipped: alpha-beta has seen that they cannot change the decision.',
      },
      {
        label: 'The move', tag: 'Watch', from: 30, to: 30, focus: {},
        title: 'Square 5 wins',
        text: 'Square 5 blocks O and makes two threats at once. O can stop only one of them.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Same answer, less work',
        text: 'Plain minimax looks at 45 positions here, alpha-beta at 16, and both choose the same move. Click the board in the simulator to try your own position.',
      },
    ],
  },
  network: {
    example: { algo: 'network', options: { data: 'xor', k: '3', rate: '2', seed: '1', item: '3' } },
    steps: [
      {
        label: 'The network', tag: 'Concept', from: 0, to: 1, focus: {},
        title: 'Units and weights',
        text: 'Two inputs, three hidden units and one output, joined by weights. A thick line is a big weight, a dashed one is negative. The task is XOR: answer 1 when exactly one input is 1.',
      },
      {
        label: 'Forward', tag: 'Watch', from: 2, to: 6, focus: {},
        title: 'Numbers flow to the right',
        text: 'Each unit multiplies its inputs by the weights, adds them up with its shift, and squeezes the sum between 0 and 1. The last one is the answer, and the loss says how wrong it is.',
      },
      {
        label: 'Backward', tag: 'Watch', from: 7, to: 11, focus: {},
        title: 'The error flows back',
        text: 'The output gets a delta from the error. It travels back through the weights, so every hidden unit gets its share of the blame, and every weight its gradient.',
      },
      {
        label: 'Update', tag: 'Watch', from: 12, to: 13, focus: {},
        title: 'Correct every weight a little',
        text: 'Every weight moves a small step against its gradient. The same example now has a slightly smaller loss.',
      },
      {
        label: 'Train', tag: 'Watch', from: 14, to: 22, focus: {},
        title: 'Again and again',
        text: 'All four examples are repeated for many rounds. The curve shows the average loss. It often stays flat for a while and then drops quickly.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'It has learned XOR',
        text: 'The network answers all four examples correctly, which a single perceptron never could. Try two hidden units and other seeds in the simulator: some networks get stuck.',
      },
    ],
  },
  qlearning: {
    example: { algo: 'qlearning', options: { data: 'room', alpha: '0.5', gamma: '0.9', epsilon: '0.2', seed: '1' } },
    steps: [
      {
        label: 'The world', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'An agent without a map',
        text: 'The agent stands on the start square. The goal gives +10, a trap −10 and every other move −1. It knows none of this; it can only try.',
      },
      {
        label: 'First tries', tag: 'Watch', from: 1, to: 8, focus: {},
        title: 'Try, see, remember',
        text: 'After each move the agent updates one number: how good that move was in that square. At the start it mostly learns that moves cost something and traps hurt.',
      },
      {
        label: 'Many episodes', tag: 'Watch', from: 9, to: 16, focus: {},
        title: 'Good news travels back',
        text: 'It plays 300 times. The square before the goal learns first that the goal is near, then the one before that, and so on. The arrows show the best move known.',
      },
      {
        label: 'The walk', tag: 'Watch', from: 17, to: 23, focus: {},
        title: 'Follow the arrows',
        text: 'Without random moves the agent now follows its best values, and walks around the traps to the goal.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Learned from rewards alone',
        text: 'Nobody told the agent where the goal was. In the simulator, click squares to build your own grid, or change how often it explores.',
      },
    ],
  },
  dtree: {
    example: { algo: 'dtree', options: { data: 'tennis', example: '' } },
    steps: [
      {
        label: 'The table', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Fourteen days of tennis',
        text: 'Each row is a day with its weather, and the last column says whether people played. The goal is a short list of questions that predicts it.',
      },
      {
        label: 'Entropy', tag: 'Watch', from: 1, to: 1, focus: {},
        title: 'How mixed are the results?',
        text: 'Nine days say Yes and five say No. The entropy, 0.94 bits, measures that mix: 0 would mean that all days agree.',
      },
      {
        label: 'Best question', tag: 'Watch', from: 2, to: 6, focus: {},
        title: 'Which question tells the most?',
        text: 'Every column is tried. Outlook sorts the days best, with a gain of 0.247 bits, so it becomes the first question.',
      },
      {
        label: 'Repeat', tag: 'Watch', from: 7, to: 21, focus: {},
        title: 'The same for every answer',
        text: 'Overcast days are always Yes, so that branch is done. Sunny days need a question about humidity, rainy days one about the wind.',
      },
      {
        label: 'Classify', tag: 'Watch', from: 22, to: 24, focus: {},
        title: 'A new day arrives',
        text: 'Sunny, cool, high humidity, strong wind. The tree asks about the outlook, then the humidity, and answers No.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Questions anyone can follow',
        text: 'The tree gets all 14 days right with three questions. In the simulator you can click any cell to change it and see how the tree changes.',
      },
    ],
  },
  hmac: {
    example: { algo: 'hmac', options: { mode: 'tag', key: 'Jefe', message: 'what do ya want for nothing?' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A tag only the key holder can make',
        text: 'Two sides share a secret key. The sender sends a message with a tag made from the key and the message; the receiver makes the tag again and compares. Here the key is "Jefe".',
      },
      {
        label: 'Key block', tag: 'Watch', from: 0, to: 1, focus: { labels: ['Key K'] },
        title: 'Fit the key to one block',
        text: 'SHA-256 reads 64-byte blocks. The 4-byte key fits, so it is padded with 60 zero bytes. A key longer than 64 bytes would be hashed first.',
      },
      {
        label: 'ipad', tag: 'Watch', from: 2, to: 5, focus: { labels: ['Key K', 'K \u2295 ipad'] },
        title: 'Mix in ipad',
        text: 'Every byte of the key block is XORed with 0x36, called ipad. The zero bytes all become 36.',
      },
      {
        label: 'Inner hash', tag: 'Watch', from: 6, to: 7, focus: { labels: ['K \u2295 ipad', 'Inner hash'] },
        title: 'The inner hash',
        text: 'The message goes after that block, and SHA-256 of all 92 bytes gives the 32-byte inner hash.',
      },
      {
        label: 'Tag', tag: 'Watch', from: 8, to: 13, focus: { labels: ['K \u2295 opad', 'Tag'] },
        title: 'Mix in opad and hash again',
        text: 'The key block is XORed with 0x5c, called opad. SHA-256 of that block followed by the inner hash is the tag, 5bdcc146\u2026',
      },
      {
        label: 'Why twice', tag: 'Watch', from: 14, to: 14, focus: {},
        title: 'Why two hashes',
        text: 'A plain SHA-256 of key and message can be extended by anyone who sees it, without the key. The outer hash hides the inner state, so that trick fails.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'The tag for "Jefe"',
        text: 'The tag matches the official test value (RFC 4231, case 2). In verify mode the receiver recomputes it and compares all 32 bytes in constant time; a changed message or wrong key fails.',
      },
    ],
  },
  sha256: {
    example: { algo: 'sha256', options: { mode: 'hash', rounds: 'grouped', message: 'abc' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'A fingerprint for data',
        text: 'SHA-256 turns any message into a 256-bit fingerprint. The same input always gives the same fingerprint, but you cannot run it backwards, and changing one letter changes everything.',
      },
      {
        label: 'Padding', tag: 'Watch', from: 1, to: 3, focus: {},
        title: 'Fill a 512-bit block',
        text: 'The 3 bytes of "abc" get a 1 bit, then zeros, then the message length, so they fill exactly one 512-bit block.',
      },
      {
        label: 'Schedule', tag: 'Watch', from: 4, to: 52, focus: {},
        title: 'Stretch 16 words into 64',
        text: 'The block is read as 16 words, W0 to W15. Each further word is mixed from four earlier ones with rotations and shifts, until there are 64.',
      },
      {
        label: 'Rounds', tag: 'Watch', from: 53, to: 64, focus: {},
        title: '64 rounds of mixing',
        text: 'Eight working values, a to h, are stirred once per word. Each round adds a word and a constant, rotates, and passes the values along.',
      },
      {
        label: 'Digest', tag: 'Watch', from: 65, to: 66, focus: {},
        title: 'Add and join',
        text: 'The mixed values are added to the starting hash words, and the eight words are joined into the 256-bit digest.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'The fingerprint of "abc"',
        text: 'SHA-256("abc") starts ba7816bf… and matches the official test value. Git commits, downloads and blockchains rely on such fingerprints to notice any change.',
      },
    ],
  },
  'password-hashing': {
    example: { algo: 'password-hashing', options: { account: 'alice', iterations: '4', message: 'password', key: 'password' } },
    steps: [
      {
        label: 'The idea', tag: 'Concept', from: 0, to: 0, focus: {},
        title: 'Never store the password itself',
        text: 'A site keeps a hash of each password and hashes the login attempt to compare. Four accounts go through five stages: plain hashes, a leaked table, salts, PBKDF2 and a login check.',
      },
      {
        label: 'Plain hashes', tag: 'Watch', from: 0, to: 3, focus: { labels: ['Plain hashes'] },
        title: 'Same password, same hash',
        text: 'Each account stores SHA-256 of its password. Alice and Bob both use "password", so their stored hashes are identical, and anyone reading the table can see that.',
      },
      {
        label: 'Leaked table', tag: 'Watch', from: 4, to: 7, focus: { labels: ['Plain hashes', 'Leaked table'] },
        title: 'Look up common passwords',
        text: 'An attacker hashes common passwords once and keeps the results. Every account here matches that table, so all four passwords fall at once.',
      },
      {
        label: 'Salts', tag: 'Watch', from: 8, to: 12, focus: { labels: ['Leaked table', 'Unique salts'] },
        title: 'A random salt per account',
        text: 'Each account gets its own random 16-byte salt, and the site stores SHA-256(salt || password). Alice and Bob now have different hashes, and the leaked table matches none of them.',
      },
      {
        label: 'PBKDF2', tag: 'Watch', from: 13, to: 28, focus: { labels: ['Unique salts', 'PBKDF2'] },
        title: 'Make every guess expensive',
        text: 'PBKDF2 repeats HMAC-SHA-256 and XORs the results together. With 4 iterations each guess costs 4 HMACs; real services use hundreds of thousands, so guessing becomes slow.',
      },
      {
        label: 'Login', tag: 'Watch', from: 29, to: 33, focus: { labels: ['PBKDF2', 'Login check'] },
        title: 'Check a login',
        text: 'At login the site repeats PBKDF2 on the typed password with Alice\'s stored salt and iteration count, then compares the two keys in constant time. They match, so the login is accepted.',
      },
      {
        label: 'Recap', tag: 'Recap', from: 'end', to: 'end', focus: {},
        title: 'Salt, then stretch',
        text: 'Salts stop precomputed tables and hide shared passwords; PBKDF2 slows every guess. This is a teaching implementation: real services should use Argon2id, scrypt, bcrypt or PBKDF2 with a high work factor.',
      },
    ],
  },
};

module.exports = { course, lessons };
