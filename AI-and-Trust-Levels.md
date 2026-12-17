# Noble OS - AI & Trust Levels

Noble OS source adopts IASoft trust levels:

1) T0 - Critical Production Code - Written Strictly by Human (**No AI, including autocomplete, is allowed**) - Reviewed by Humans **and** AI (both)
2) T1 - Non-Critical Direct Production Code - Co-written by Humans and AI (**AI must not write code on its own or carry out non-trivial tasks**) - Reviewed by Humans
3) T2 - Dev Tooling, Supplementary Tests, Experiments and other Non-Critical Supplementary Code and Tasks - Human must be in the loop, but solely directing is acceptable. Human does not need to be actively invovled in the code here. - Reviewed by Humans

## Tree Trust Levels

| Tree | Trust Level |
| --- | --- |
| base | T0 |
| loader | T0 |
| kernel | T0 |
| cmake | T1 |
| tools | T2 |
| .github | T2 |
| os | T0 + T1 + T2 |
