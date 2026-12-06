# Test cases
Run `./ecommerce --test` without `-DNDEBUG` to enable assertions. The automated checks passed on the build used to create this package.

| Input / operation | Expected output or state | Verification |
|---|---|---|
| Seed | 30 products, 10 customers, 10 purchases | Automated |
| Find ID 1 | Sales = 1 | Automated |
| Add duplicate ID 1 | Rejected | Automated |
| Add 31 Test 10 1 | Success | Automated |
| Update 31 to price 2, stock 1 | Success; first BST inorder ID 31 | Automated |
| Order customer 1, IDs 31,31 | Rejected; stock stays 1 | Automated |
| Remove 31 | Lookup fails; other records remain | Automated |
| Sort price | Nondecreasing prices | Automated |
| Recommend ID 1 | First recommendation ID 2 | Automated |
| BFS and DFS from 1 | Each visits 21 reachable products | Automated |
| Update ID 1 stock to 2 | Below threshold 5 | Automated |
| Heap top | Maximum sales count 2 | Automated |
| Customer 1 history | Two purchased items | Automated |
| Name search Product_1 | Matching product | Manual scenario |
| Order customer 1, IDs 1,2 | Accepted if sufficient stock; both stocks decrement | Manual scenario |
| Sort modes 1 and 2 | Descending sales and stock respectively | Manual scenario |
| Invalid menu token | Clears input and displays menu again | Manual scenario |
| Remove nonexistent ID 999 | Rejected | Manual scenario |

Manual scenarios are provided for student verification and are not claimed as independently passed here. Benchmark command measures timing, not correctness.
