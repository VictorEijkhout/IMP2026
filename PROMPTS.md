# Prompts

All of the user's prompts for this project, in order, quoted verbatim.
Claude appends each new prompt to this file at the start of handling it.

1. > 1. Write a class "coordinate", templated by a dimension parameter d, that describes a coordinate in d-dimensional space.
   > 2. There is a "less than" relation on coordinates, where a coordinate p is less than q if all of its are strictly less.
   > 3. Let a d-dimensional coordinate P be given, which models the number of processors.
   > 4. Write a class "domain" that is determined by two coordinates P and Q and contains all p that are p>=P and p<Q
   > 5. Write a class "decomposition" which given a coordinate N and a coordinate P, that assigns to each processor coordinate p<P a d-dimensional sub domain such that the union of all processor domains is the domain of all n>=0, n<N
   > 6. Write unit tests for all these classes, to be tested for d=1, d=2, d=3

2. > If you do
   >
   > module load gcc/15
   > module load catch2/3.16
   >
   > you get the catch2 framework. Please rewrite the unit tests in this framework.
   >
   > Also, supply a CMakeLists.txt instead of a Makefile.

3. > Please use std::print or std::format and a templated std::formatter instead of "friend std::ostream&"

4. > Please split the tests.cpp into separate files for coordinate, domain, and decomposition tests.

5. > commit this

6. > add build/ to .gitignore

7. > yes, commit it

8. > I would like to refine the definition of the "decomposition" class.
   > Please make classes:
   >
   > * processor grid: this is defined by a d-dimensional coordinate P and contains all coordinates p<P. It has a method "number_of_processors" which should return the product of all the components of P.
   > * domain_grid: this is defined by d-dimensional coordinates M<N and contains all coordinates M<=n<N. It has a method "number_of_grid_points.
   > * Add tests for the number_of.... methods.
   > * Now the decomposition is based on a processor_grid and a domain_grid
   > * Add some easily comprehended tests: let the domain grid be determined by 0 and N, and the processor grid by P, and N is a multiple kP. Then each processor should own a k by k by ..... subdomain.

9. > what is the use of the "key" function in "check_decomposition"?

10. > I'm starting to add my own comments, marked with "//VLE". Please leave those alone.

11. > Next please implement operators on coordinates and domains. If p is a 2D coordinate, p.shift( {1,0} ) should shift the components. Also p.divide( {2,1} ) should use integer division on the components. Also p.multiple( {1,3} ) multiplies the components.
    >
    > Next, if a domain is determined by P and Q, and applying shift/multiple/divide to a domain gives the domain determined by applying that operation to P and Q.
    >
    > Write tests for this, in a separate file tests_operation.cpp.

12. > Stick to your naming pattern: rename tests_operation to test_operation

13. > commit this

14. > What is the difference between the main branch and split-tests

15. > merge split-tests into main

16. > push main

17. > delete the split-tests branch

18. > Next create a "parallel_domain_grid" class, which is constructed from an MPI communicator and a domain_grid.
    >
    > * first create an MPI_Comm_cart from the MPI communicator,
    > * then make a processor_grid from the cartesian communicator
    > * then make a domain_grid
    > * and each process allocates a "vector<double>" of size the number of points in its domain
    >
    > Like the domain_grid and processor_grid, this needs to be templated over the space dimension d.
    >
    > Make catch2 tests, for instance to test that the sum of allocations is the total size of the domain_grid

19. > in test_common.hpp you define "key_t" but this name is also used by some system libraries.
    > please rename it to something less conflict-prone

20. > commit this and push

21. > merge it into main and push

22. > delete the parallel-domain-grid branch

23. > where does the string "mpi_np1" during the test runs come from?

24. > Some tests failed. I get the suggestion:
    >
    > Use "--rerun-failed --output-on-failure" to re-run the failed cases verbosely.
    >
    > Where should I add these options?

25. > In the test_parallel_domain, what is the TEMPLATE_TEST_CASE and where is the DIMS parameter set?

26. > Next bit of functionality.
    >
    > Implement intersections of domains.
    >
    > * Say you have a domain D
    > * and a domain D.shift( somevector )
    > * the intersection of the two is another domain
    >
    > Implement this and make unit tests.

27. > commit this and push

28. > merge it into main and push

29. > delete the domain-intersection branch

30. > Here's an easy one. Add operators to the parallel_domain_grid.

31. > A please
    >
    > *(answer to Claude's question about which operators: option A, shift/multiple/divide)*

32. > commit this and push

33. > merge it into main and push

34. > delete the parallel-operations branch

35. > Can you generate doxygen documentation for the classes implemented so far?

36. > Doxygen has been installed, please generate the docs: html and pdf

37. > commit this and push

38. > merge it into main and push

39. > delete the doxygen-docs branch

40. > I've edited the main page a little. Please preserve my introduction text.
    > How can I add comments to the mainpage.dox file?

41. > Ok. My introduction is now demarcated by html comments.

42. > commit this and push

43. > Ok, let's use the intersection mechanism.
    >
    > * Say you have a parallel domain grid G, meaning that each process p has a domain D_p.
    > * Now shift that let's say by a vector v, so that each process has has a domain D_p.shift(v)
    > * For each process p, calculate the intersection of D_p.shift(v) with all other domains D_q, where q ranges over all other processes.
    > * If this intersection is non-empty, add it to a list, stored on process p.
    > * Introduce a new concept of "beta distribution" which is the concept of storing on each process a list of domains.
    >
    > Implement this and write unit tests.

44. > commit this and push

45. > merge it into main and push

46. > delete the beta-distribution branch

47. > Can you make a file of all of my prompts so far, and keep it updated with future prompts?

48. > commit this and push

49. > merge it into main and push

50. > delete the prompt-log branch

51. > How many tokens have you used so far on this project?

52. > Write a union operator for domains:
    >
    > * say process p has a domain d,
    > * and you have an operator "shift(v)" where v is some vector,
    > * then the union can compute a domain dprime that is the smallest domain enclosing both d and d.shift(v)

53. > commit this and push

54. > merge it into main and push

55. > delete the domain-union branch

56. > commit this and push

57. > You have implemented the shift/multiple/divide operations on coordinates and domains.
    > Please make a separate class "operation", and instead of
    >
    > coordinate coordinate::shift()
    >
    > we will now have
    >
    > operation::operation( std::string /* for instance "shift" */, .... operate amount ...);
    > coordinate coordinate::operate( const operation& );
    > domain domain::operate( const operation& )

58. > commit this and push

59. > merge it into main and push

60. > delete the operation-class and prompt-log-update branches

61. > Let's do a small extension.
    >
    > For the coordinate class and anything that builds on it extend the "operate" method to take multiiple operators. In that case
    >
    > somedomain.operate( op1,op2,op3, ... )
    >
    > should take the union of
    >
    > somedomain.operate( opx )
    >
    > for all x.

62. > C: it only makes sense for domains.
    >
    > *(answer to Claude's question about what coordinate::operate with several operations should return: option C, domains only)*

63. > commit this and push

64. > merge it into main and push
