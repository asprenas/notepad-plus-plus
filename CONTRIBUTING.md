# Contributing

***Ask not what Notepad++ can do for you - ask what you can do for Notepad++***

These rules are for **Notepad++ Qt**, the cross-platform port in this repository. To contribute to the original Win32 Notepad++, see the [upstream rules](https://github.com/notepad-plus-plus/notepad-plus-plus/blob/master/CONTRIBUTING.md).

## Reporting problems

GitHub Issues are disabled in this repository. If you can fix a problem, open a pull request and describe the problem in it:

1. Check the [change log](docs/CHANGELOG.md) and the existing pull requests to see if it has already been fixed.
2. Start with the `-noPlugin` command line option to see if a plugin is the problem.
3. Give the steps to reproduce it, the OS, and the text of the menu `?>Debug Info...`.

Do not report problems of the port to the original Notepad++ project, unless they also happen in the original Win32 version.

## Pull Requests

*The first rule of Notepad++ is: you do not ask for permission to contribute.*<br/>
*The second rule of Notepad++ is: you DO NOT ask for permission to contribute.*

Just do your contribution if you have something to offer, and your pull requests are welcome.

However, they may be rejected for various reasons:
- Every Pull Request, except for translations and user documentation, needs to describe the problem it solves or the feature it adds, and link the related Pull Requests with `#NN` if there are any. Do not use `fix #NNNNN` with issue numbers of the original project.
- Pull Requests only for fixing typos or renaming graphic items are likely to be rejected.
- A project administrator will review every Pull Request.  If the PR meets all the requirements, follows the guidelines, follows the coding style, and the administrator feels it's appropriate to add to the codebase, the PR may be approved and merged (approval can be implicit by merging it).  The administrator or other project volunteers may request improvements to a PR.  The administrator may choose to reject a PR if the administrator does not believe it meets requirements, follows guidelines or coding style, or otherwise feels it is not appropriate to add to the code base.

For a large change, open a draft Pull Request early. It allows the change to be discussed before most of the work is done, preventing wasted effort.

### AI assisted Pull Requests

> [!IMPORTANT]  
> All pull requests that use an LLM must strictly follow the [AI Guidelines](AGENTS.md).

- You must read and understand the [requirements](AGENTS.md) and follow the requirements for the "contributor" mentioned there.
- You must disclose your use of an LLM in the commit message and include the model used in a `Co-Authored-By` trailer.
- You should write code comments yourself.
- You must be able to explain, in your own words, every line of code in a patch you created with the help of an LLM.
- You must not use an LLM when communicating with others; write comments and replies yourself.
- You must enable GitHub Actions on your fork. All required build workflows must pass successfully, with no new compiler warnings. The workflows are started by hand.
- You must run `bash ci/local-ci.sh` before pushing, and say which platforms were not built or tested.
- You must test the executable locally. You can build it with the [build guide](docs/build/build.md) (Korean), or download the artifacts created by GitHub Actions on your fork.
- You must read and understand the comments on and reasons for closed pull requests, and incorporate that feedback into the updated code before submitting a new PR similar to a previously closed one.
- You are limited to seven concurrently open pull requests.

> [!WARNING]  
> Any pull request that uses an LLM and does not adhere to these requirements will be rejected and closed.

### Guidelines for pull requests

1. Respect the existing coding style. Observe the code near your intended change, and attempt to preserve the style of that code with the changes you make.
2. Create a new branch for each PR. **Make sure your branch name wasn't used before** - you can add date (for example `patch3_20200528`) to ensure its uniqueness.
3. Single feature or bug-fix per PR.
4. Create a PR with a single commit to make the review process easier.
5. For the PR of translation, don't guess or use the next version number. Use the current version number instead.
6. Make your modification compact - don't reformat source code in your request. It makes code review more difficult.
7. PR of reformatting (changing of ws/TAB, line endings or coding style) of source code won't be accepted.
8. PR of only typo fixing or code refactoring won't be accepted.
9. The PR for the enhancement of Function List parser should also include unit test. Please refer [here](https://npp-user-manual.org/docs/function-list/#contribute-your-new-or-enhanced-parser-rule-to-the-notepad-codebase) for more information. 
10. Address the review change requests by pushing new commits to the same PR. Avoid amending a commit and then force pushing it.
11. When creating new PR, base it on the latest `master` of this repository, not on the `master` of the original project.
12. Do not merge the original project's `master` in your PR: the maintainer does it separately. If you need to fix a merge conflict, rebase your branch onto the latest `master` of this repository.
13. Finally, please test your pull requests, at least once. The port supports Windows, Linux and macOS (see [supported systems](SUPPORTED_SYSTEM.md)): say in the PR on which of them you tested.

In short: The easier the code review is, the better the chance your pull request will get accepted.

### Coding style

![stay clean](https://notepad-plus-plus.org/assets/images/good-bad-practice.jpg)

#### CODE OF THE QT PORT

The code in `app/` has its own style. Where it differs from the sections below, follow this list and the code near your change:

- Indent with 4 white-spaces, not tabs.
- The opening brace of a function is on its own line. The opening brace of `if`, `for`, `while` and `switch` is on the same line, and the braces can be omitted for a single statement.
- Member variables of classes start with `m_`.
- `app/core/` uses QtCore only (no QtGui or QtWidgets) and UTF-8 `std::string`. Windows headers and wide strings are allowed only in `app/core/platform/win/`. `ci/check-core-rules.sh` checks it.
- Wrap new UI text in `tr()`, or use the existing text of the original language files if there is one. See the translation section of the [build guide](docs/build/build.md).

The sections below are the style of the original Notepad++ code (`PowerEditor/`). Their other advice is also useful for the port.

#### GENERAL

1. Do not use Java-like braces

    * Good:

    ```cpp
    void MyClass::method1()
    {
        if (aCondition)
        {
            // Do something
        }
    }
    ```

    * Bad:

    ```cpp
    void MyClass::method1() {
        if (aCondition) {
            // Do something
        }
    }
    ```

    However, the method definition could be defined in a header file (.h), if there's one line code only. In this case, Java-like braces should be used.

    * Good:
  
    ```cpp
    class MyClass
    {
    public:
        void method1();
        int method2() {
            return _x; // only one line code can be placed in .h as method definition
        }

    private:
        int _x;
    }
    ```

    For try bloc, Java-like braces should be used as well, in .cpp or .h files.

    * Good:
  
    ```cpp
    try {
        // instructions
    }
    catch (...)
    {
        // instructions
    }
    ```

2. Use tabs instead of white-spaces (we usually set our editors to 4 white-spaces for 1 tab, but the choice is up to you)

3. Always leave one space before and after binary and ternary operators

    * Good:

    ```cpp
    if (a == 10 && b == 42)
    ```

    * Bad:

    ```cpp
    if (a==10&&b==42)
    ```

4. Only leave one space after semi-colons in "for" statements

    * Good:

    ```cpp
    for (int i = 0; i != 10; ++i)
    ```

    * Bad:

    ```cpp
    for(int i=0;i<10;++i)
    ```

5. Function names are not separated from the first parenthesis

    * Good:

    ```cpp
    foo();
    myObject.foo(24);
    ```

    * Bad:

    ```cpp
    foo ();
    ```

6. Keywords are separated from the first parenthesis by one space

    * Good:

    ```cpp
    if (true)
    while (true)
    ```

    * Bad:

    ```cpp
    if(myCondition)
    ```

7. Switch

    * Use the following indenting for "switch" statements:

    ```cpp
    switch (test)
    {
        case 1:
        {
            // Do something
            break;
        }
        default:
            // Do something else
    } // No semi-colon here
    ```

    * If possible use `default` statement, and prefer using it as last case.
    * When using switch with enum or known range, try to cover all values if not using `default`.

    ```cpp
    enum class Test {val1, val2, val3}

    switch (Test)
    {
        case Test::val1:
        {
            // Do something
            break;
        }

        //case Test::val2:
        //case Test::val3:
        default: 
            // Do something else
    } // No semi-colon here
    ```

    When using `default` adding uncovered values as comments can help to convey intention.

    * Use `[[fallthrough]]` if fall through is intended.

    ```cpp
    switch (test)
    {
        case 1:
        {
            // Do something
        }
        // I want fall through // adding comment can help to convey intention
        [[fallthrough]];

        case 2:
        {
            // Do something
            break;
        }

        default:
            // Do something else
    } // No semi-colon here
    ```

8. Avoid magic numbers

    * Good:

    ```cpp
    if (foo == I_CAN_PUSH_ON_THE_RED_BUTTON)
        startTheNuclearWar();
    ```

    * Bad:

    ```cpp
    while (lifeTheUniverseAndEverything != 42)
        lifeTheUniverseAndEverything = buildMorePowerfulComputerForTheAnswer();
    ```

9. Prefer enums for integer constants

10. Use initialization with curly braces

    * Good:

    ```cpp
    MyClass instance{10.4};
    ```

    * Bad:

    ```cpp
    MyClass instance(10.4);
    ```

11. Always use `empty()` for testing if a string is empty or not

    * Good:

    ```cpp
    if (!string.empty())
    ...
    ```

    * Bad:

    ```cpp
    if (string != "")
    ...
    ```

12. Always use `C++ conversion` instead of `C-Style cast`

    * Generally, all the conversion among types should be avoided. If you have no choice, use C++ conversion.

    * Good:

    ```cpp
    char aChar = static_cast<char>(_pEditView->execute(SCI_GETCHARAT, j));
    ```

    * Bad:

    ```cpp
    char aChar = (char)_pEditView->execute(SCI_GETCHARAT, j);
    ```

13. Use `!` instead of `not`, `&&` instead of `and`, `||` instead of `or`

    * Good:

    ```cpp
    if (!::PathFileExists(dir2Search))
    ```

    * Bad:

    ```cpp
    if (not ::PathFileExists(dir2Search))
    ```

14. Always initialize local and global variables

    * For primitive types and enum prefer initialization with `=`.
    * For other prefer `{}`-initializer syntax.
    * For "numerical" variables using literal suffix can help to convey intention.

    ```cpp
    constexpr float g_globalVariable = 0.0F;

    void test()
    {
      constexpr UINT strLen = 1024U;
      wchar_t myString[strLen]{};
    }
    ```

#### NAMING CONVENTIONS

1. Classes uses Pascal Case

    * Good:

    ```cpp
    class IAmAClass
    {};
    ```

    * Bad:
  
    ```cpp
    class iAmAClass
    {};
    class I_am_a_class
    {};
    ```

2. Methods & method parameters

    * Use camel Case

    ```cpp
    void myMethod(uint myVeryLongParameter);
    ```

3. Member variables

    * Any member variable name of class/struct should be preceded by an underscore.

    ```cpp
    public:
        int _publicAttribute;
    private:
        int _pPrivateAttribute;
        float _pAccount;
    ```

4. Always prefer a variable name that describes what the variable is used for

    * Good:

    ```cpp
    if (hours < 24 && minutes < 60 && seconds < 60)
    ```

   * Bad:

    ```cpp
    if (a < 24 && b < 60 && c < 60)
    ```

#### COMMENTS

1. Use C++ comment line style rather than C comment style

   * Good:

    ```cpp
    // Two lines comment
    // Use still C++ comment line style
    ```

   * Bad:

    ```cpp
    /*
    Please don't piss me off with that
    */
    ```

#### BEST PRACTICES

1. Use C++11/14/17/20 whenever it is possible.

2. Use C++11 member initialization feature whenever it is possible.

    ```cpp
    class Foo
    {
        int value = 0;
    };
    ```

3. Incrementing
    * Prefer Pre-increment

    ```cpp
    ++i
    ```

    * Over Post-increment

    ```cpp
    i++
    ```

   (It does not change anything for built-in types but it would bring consistency)

4. Avoid using pointers. References are preferred instead. You might need the variable to be assigned a `NULL` value: in this case the `NULL` value has semantics and must be checked. Wherever possible, use a SmartPtr instead of old-school pointers.

5. Avoid using new if you can use automatic variable. However, avoid `shared_ptr` as much as possible. Prefer `unique_ptr` instead.

6. Don't place any "using namespace" directives in headers.

7. Compile time is without incidence. Increasing compile time to reduce execution time is encouraged.

8. Code legibility and length is less important than easy and fast end-user experience.

9. Prefer `constexpr` over `const` if value can be evaluated at compile time.

10. Check if there are helper functions in headers or lambda functions to reuse them instead of writing new code.

    * Example

    ```cpp
    // in StaticDialog.h
    isCheckedOrNot();
    setChecked();

    // in Parameters.cpp
    parseYesNoBoolAttribute();
    ```

11. Check if there are already defined global variables, and reuse them instead of defining new ones.

12. Avoid "Yoda conditions".

    * Good:

    ```cpp
    if (iAmYourFather == true)
    ...
    ```

    * Bad:

    ```cpp
    if (true == iAmYourFather)
    ...
    ```

13. Check [C++ Core Guidelines](https://github.com/isocpp/CppCoreGuidelines/blob/master/CppCoreGuidelines.md) for additional guidelines.
