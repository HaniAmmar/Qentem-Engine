# Qentem Template Engine

Qentem's template engine turns data into structured text such as HTML, JSON, or plaintext. Tags embedded in a template read values, evaluate expressions, branch, loop, and render other templates.

A central design principle is that templates are **rendered**, not assembled from intermediate strings. A sub-template is rendered directly into the same output stream as its parent, so a complex page can be composed without first rendering each piece into a separate buffer.

This guide covers the syntax and behavior of every tag. [Sub-templates](#sub-templates-st) get the most space because they involve rendering semantics, caching, and page composition.

## Contents

- [Quick start](#quick-start)
- [Tags at a glance](#tags-at-a-glance)
- [Variables: `var` and `raw`](#variables-var-and-raw)
- [Math and expressions](#math-and-expressions)
- [Super variable: `svar`](#super-variable-svar)
- [Conditionals](#conditionals)
- [Loops](#loops)
- [Sub-templates: `st`](#sub-templates-st)
- [Best practices](#best-practices)
- [Further reading](#further-reading)

---

## Quick start

Parse some JSON, write a template, render it into a stream:

```cpp
#include "Qentem/JSON.hpp"
#include "Qentem/Template.hpp"

#include <iostream>

using Qentem::StringStream;
using Qentem::Template;
using Qentem::Value;
using Qentem::JSON;

int main() {
    Value<char> value = JSON::Parse(R"(
[
    {
        "major": "Computer Science",
        "students": [
            { "Name": "Student1", "GPA": 3.2 },
            { "Name": "Student2", "GPA": 3.8 },
            { "Name": "Student3", "GPA": 2.8 }
        ]
    },
    {
        "major": "Math",
        "students": [
            { "Name": "Student4", "GPA": 3.0 },
            { "Name": "Student5", "GPA": 2.5 },
            { "Name": "Student6", "GPA": 2.4 }
        ]
    }
]
    )");

    const char *content = R"(
<html>

<body>
    <div>
        <h2>Students' list:</h2>
        <loop value="department_val">
            <h3>Major: {var:department_val[major]}</h3>
            <ul>
            <loop set="department_val[students]" value="student_val">
                <li>
                    <span>Name: {var:student_val[Name]}</span>
                    <span>
                        GPA: {var:student_val[GPA]}
                        <if case="{var:student_val[GPA]} < 2.5"> (Inform adviser!)
                        <else if case="{var:student_val[GPA]} >= 3.5"> (President's List!)
                        <else if case="{var:student_val[GPA]} >= 3.0"> (Dean's List!)
                        </if>
                    </span>
                </li>
            </loop>
            </ul>
        </loop>
    </div>
</body>

</html>
)";

    StringStream<char> stream;

    Template::Render(content, value, stream);
    std::cout << stream << '\n';
}
```

The rendered page contains, with whitespace trimmed:

```txt
Major: Computer Science
    Name: Student1   GPA: 3.2   (Dean's List!)
    Name: Student2   GPA: 3.8   (President's List!)
    Name: Student3   GPA: 2.8
Major: Math
    Name: Student4   GPA: 3     (Dean's List!)
    Name: Student5   GPA: 2.5
    Name: Student6   GPA: 2.4   (Inform adviser!)
```

`3.0` renders as `3` because trailing fractional zeros are dropped (see [number formatting](#number-formatting)).

---

## Tags at a glance

| Tag | Purpose | Supports |
|-----|---------|----------|
| `{var:...}` | Render a value with HTML escaping. | Nested keys/indexes, strings, numbers |
| `{raw:...}` | Render a value without escaping. | Same as `var` |
| `{math:...}` | Arithmetic, logic, or bitwise operations. | Numbers, variables, nested expressions |
| `{svar:template, ...}` | Substitute `{0}` to `{9}` in a string template. | Up to 10 variables, expressions, or raw values |
| `{if case="..." true="..." false="..."}` | Inline conditional rendering. | Variables, math, constants |
| `<if case="...">...</if>` | Conditional block with full logic flow. | `elseif` / `else if`, `else`, nested blocks |
| `<loop set="..." value="..." group="..." sort="...">...</loop>` | Iterate over a collection with sorting and grouping. | Arrays, objects |
| `{st:...}` | Render another template selected by a template ID. | Dynamic template selection, nesting, shared render data |

**Legend**

- `...` stands for an expression, key, or identifier.
- Attribute values may be single- or double-quoted.
- `{st:...}` differs from `{var:...}` and `{raw:...}`: it selects and renders another template instead of writing a value as text.

**Unresolved tags.** When a `{var:...}`, `{raw:...}`, `{math:...}`, `{svar:...}`, or `{st:...}` tag cannot be resolved, for example because a key is missing, Qentem writes the original tag to the output literally. A template never silently drops a tag that failed:

```txt
{var:missing}   renders   {var:missing}
```

A literal tag in your output therefore usually means a missing key.

---

## Variables: `var` and `raw`

### `{var:...}`

```txt
{var:key}
{var:user[name]}
{var:items[0][price]}
```

| Example | Resolves |
|---------|----------|
| `{var:key}` | A top-level key |
| `{var:user[name]}` | A key of a nested object |
| `{var:items[0][price]}` | An array element, then a key of that element |

`{var:...}` resolves the path and writes the value with HTML-sensitive characters escaped. Use it for any browser-visible data.

| Character | Written as |
|-----------|------------|
| `&` | `&amp;` |
| `<` | `&lt;` |
| `>` | `&gt;` |
| `"` | `&quot;` |
| `'` | `&apos;` |

### `{raw:...}`

```txt
{raw:html_block}
{raw:user[signature]}
```

`{raw:...}` resolves a value exactly like `{var:...}` but writes it unescaped.

> [!WARNING]
> Use `{raw:...}` only with trusted input, such as validated HTML fragments.

`{raw:...}` never selects another template. For template composition, use [`{st:...}`](#sub-templates-st).

---

## Math and expressions

```txt
{math:1+2*3}
{math:{var:a}+{var:b}}
{math:(5+3*(1+2)/2^2)}
```

| Template | Renders |
|----------|---------|
| `{math:2+3*4}` | `14` |
| `{math:5/2}` | `2.5` |
| `{math:2 - -1}` | `3` |
| `{math:8^-2}` | `0.02` (see [number formatting](#number-formatting)) |
| `{math: 5>3 && 2>1}` | `1` |
| `{math: 3>4}` | `0` |

Comparisons and logical operators render `1` for true and `0` for false.

A single expression can be as large as you need. Nested parentheses, unary minus, comparisons, and mixed operators all work:

```txt
{math: 2 * 1 * 3 + 1 - 4 + (10 - 5 - 6 + 1 + 1 + 1 + 1) * (8 / 4 + 1) - 1 - -1 + 2 == ((5/5+1)*2+1)+3*3}
```

This renders `1`: both sides evaluate to `14`.

### Operators and precedence

- **Arithmetic:** `+`, `-`, `*`, `/`, `%`, `^` (`^` is exponentiation)
- **Bitwise:** `&`, `|`
- **Comparison:** `==`, `!=`, `>`, `>=`, `<`, `<=`
- **Logical:** `&&`, `||`

From highest precedence to lowest:

| Level | Operators |
|-------|-----------|
| 1 | Parentheses `( )` |
| 2 | `^` |
| 3 | `%` |
| 4 | `*`, `/` |
| 5 | `+`, `-` |
| 6 | `&` |
| 7 | `\|` |
| 8 | `<`, `<=`, `>`, `>=` |
| 9 | `==`, `!=` |
| 10 | `&&` |
| 11 | `\|\|` |

Operators on the same level are evaluated left to right, including `^`: `2^3^2` is `(2^3)^2`, which is `64`.

Two rules differ from C. `%` binds tighter than `*` and `/`, so `2*7%4` is `2*(7%4)`, which is `6`. And `&` and `|` bind tighter than comparisons, so `2&1==0` is `(2&1)==0`, which is `1`. Use parentheses whenever you want the order to be obvious to the next reader.

The `case` attribute of [`{if}`](#inline-if) and [`<if>`](#if-block) accepts the same expressions, operators, and precedence.

### Number formatting

Numbers with a fractional part are rendered with at most two decimal places by default, and trailing zeros are dropped:

| Value | Renders |
|-------|---------|
| `{math:1/3}` | `0.33` |
| `{math:100/3}` | `33.33` |
| `{var:pi}` where `pi` is `3.14159` | `3.14` |
| `{math:0.2+0.3}` | `0.5` |
| `3.0` | `3` |

This applies to `{var:...}` and `{math:...}` alike. Two compile-time macros set the defaults:

- `QENTEM_TEMPLATE_PRECISION`: the number of decimal digits. Default: `2`.
- `QENTEM_TEMPLATE_DOUBLE_FORMAT`: the notation. Default: `Digit::RealFormatType::SemiFixed`.

| Format | Behavior |
|--------|----------|
| `Default` | Same as `std::defaultfloat`. |
| `Fixed` | Same as `std::fixed`: always the given number of decimals. |
| `SemiFixed` | Same as `std::fixed`, but without unnecessary trailing fractional zeros. The template default. |
| `Scientific` | Not implemented. |

### Changing the format at runtime

`SetRealFormat(precision, type)` changes the format at any time. It is a member of `TemplateCore`, and `Template::Render` always builds its own core with the compile-time defaults, so to change the format, create the core:

```cpp
using Core = Qentem::TemplateCore<char, Qentem::Value<char>, Qentem::StringStream<char>>;

Core core{};
Qentem::Array<Qentem::Tags::TagBit> tags{};

Core::Parse(content, length, tags); // Parse once, render many times.

core.SetRealFormat(4, Qentem::Digit::RealFormatType::Fixed);
core.Render(stream, content, length, value, tags);
```

With `pi` set to `3.14159` and `three` set to `3.0`, the template `{var:pi} {var:three} {math:1/3}` renders:

| `SetRealFormat(...)` | Renders |
|----------------------|---------|
| none (`2`, `SemiFixed`) | `3.14 3 0.33` |
| `(4, SemiFixed)` | `3.1416 3 0.3333` |
| `(2, Fixed)` | `3.14 3.00 0.33` |
| `(6, Default)` | `3.14159 3 0.333333` |

The format can be changed between renders on the same core, and a sub-template inherits the format of the render that selects it. To combine `SetRealFormat` with sub-templates, populate the `TemplateDataCache` array yourself, as `Template::Render` does, and render the root through `Core::Render(stream, main_template, templates_cache, value)`.

---

## Super variable: `svar`

```txt
{svar:greeting_tpl, {var:name}, {var:place}}
```

With this data:

```json
{
  "name": "Alice",
  "place": "Qentem",
  "greeting_tpl": "Welcome {0} to {1}."
}
```

the tag renders:

```txt
Welcome Alice to Qentem.
```

- The first argument identifies the string template (`greeting_tpl` above).
- The template may contain up to 10 placeholders, `{0}` through `{9}`.
- Substitution values can be `{var:...}`, `{raw:...}`, or `{math:...}` tags.
- Placeholders may appear in any order and more than once.

```txt
{svar:sum_tpl, {math:1+1}, {raw:city}, {math:10+3}}
```

With `"sum_tpl": "{0}+{1}={2}"` and `"city": "<b>X</b>"`, this renders `2+<b>X</b>=13`. The `{raw:city}` argument is not escaped.

---

## Conditionals

### Inline if

```txt
{if case="{var:age} >= 18" true="Adult" false="Minor"}
```

- `case`: an expression or variable.
- `true` / `false`: a variable, raw value, or string literal. Both are optional. When the chosen branch is omitted, the tag renders nothing.

```txt
{if case="1==1" true="T"}     renders   T
{if case="1==2" true="T"}     renders   (nothing)
{if case="1==2" false="F"}    renders   F
```

When `case` is a bare variable, it is true for a non-empty string, `true`, or a number greater than zero. It is false for an empty string, `false`, zero or a negative number, `null`, or a missing key.

### If block

```txt
<if case="{var:score} > 90">
  Excellent!
<else if case="{var:score} > 75">
  Good job!
<else />
  Needs improvement.
</if>
```

Blocks may be nested. Several spellings are accepted and can be mixed:

```txt
<if case="...">...</if>
<if case="...">...<else />...</if>
<if case="...">...<else>...</if>
<if case="...">...<elseif case="..." />...</if>
<if case="...">...<elseif case="...">...</if>
<if case="...">...<else if case="..." />...</if>
<if case="...">...<else if case="...">...</if>
```

`elseif` and `else if` are equivalent. `<else />` and `<else>` are equivalent. The slash on a branch tag is optional.

---

## Loops

```txt
<loop set="products" value="product">{var:product[name]}</loop>
```

With this data:

```json
{ "products": [{ "name": "Pen" }, { "name": "Ink" }] }
```

the loop renders `PenInk`.

| Attribute | Required | Meaning |
|-----------|----------|---------|
| `set` | no | The collection to iterate: an array or object, given as a key path such as `products` or `dept[employees]`. When omitted, the loop iterates the root value. |
| `value` | yes | The name of the loop variable available inside the body. |
| `group` | no | Groups items by the given key. See [Grouping](#grouping). |
| `sort` | no | `ascend` or `descend`. Sorts before rendering, with or without `group`. |

Looping over an object visits its values. With the root value `[3,1,2]`:

```txt
<loop value="v" sort="descend">{var:v},</loop>
```

renders `3,2,1,`.

Loops can be nested:

```txt
<loop set="departments" value="dept">
  <loop set="dept[employees]" value="emp">
    {var:emp[name]}
  </loop>
</loop>
```

### Grouping

`group="key"` collects items that share the same value for `key`. Inside a grouped loop, the loop variable holds the **group value**. To visit the items of a group, loop over that variable.

```json
[
  { "year": 2019, "month": 4 },
  { "year": 2020, "month": 1 },
  { "year": 2017, "month": 1 },
  { "year": 2020, "month": 5 },
  { "year": 2018, "month": 2 },
  { "year": 2020, "month": 7 },
  { "year": 2018, "month": 3 }
]
```

```txt
<loop value="val_1" group="year" sort="ascend">Year({var:val_1}):
    <loop set="val_1" value="val_2">Month({var:val_2[month]})
    </loop>
</loop>
```

```txt
Year(2017):
    Month(1)

Year(2018):
    Month(2)
    Month(3)

Year(2019):
    Month(4)

Year(2020):
    Month(1)
    Month(5)
    Month(7)
```

- `{var:val_1}` is the year, the group value.
- `<loop set="val_1" ...>` iterates the items in that year's group.
- The grouping key is not repeated inside the items, so each item here holds only `month`.
- Without `sort`, groups appear in the order they are first seen (`2019`, `2020`, `2017`, `2018` here).

See `Examples/Template/Template15.cpp` for a runnable version.

---

## Sub-templates: `st`

```txt
{st:template_id}
```

The sub-template tag resolves a template ID from the render data, selects the matching template, and renders it at the position of the tag. This is **template composition**, not string substitution: the selected template is written straight into the output stream, with no temporary string in between.

### How it works

When the renderer reaches `{st:template_id}`, it:

1. Resolves `template_id` from the render data.
2. Selects the matching template from the templates available to this render.
3. Renders that template into the **same output stream**, at the position of the tag.
4. Continues rendering the parent.

The parent does not need to know the child's HTML. It needs only the tag, and render data that identifies which template belongs there.

The key is resolved like a `{var:...}` path, so nested keys work: `{st:page[body]}` selects the template whose ID is stored at `page[body]`.

### Basic example

Give each template an ID:

```cpp
enum struct TemplatesID : unsigned {
    GenericPage,
    HomePage,
    AboutPage
};
```

The generic template provides a reusable page shell:

```html
<html>
<body>
    <main id="container">{st:template_id}</main>
</body>
</html>
```

The render data selects the page:

```cpp
value["template_id"] = static_cast<unsigned>(TemplatesID::HomePage);
// or
value["template_id"] = static_cast<unsigned>(TemplatesID::AboutPage);
```

The same `GenericPage` template renders different pages without being modified.

### Template IDs

The value referenced by `{st:template_id}` is a template ID. The tag contains no template source, and the parent contains no child HTML. A layout holds a single insertion point, and the application decides what occupies it.

A template ID (`SizeT`) is the **index of the template in the template cache**. The cache grows to hold the largest ID plus one, so assign IDs sequentially starting at zero. A sparse ID such as `40` allocates 41 cache entries, most of them empty.

One way to hand out sequential IDs is a shared counter, taken once per template at static initialization:

```cpp
struct SiteCommon {
    static SizeT GetNextTemplateID() {
        const SizeT id = next_template_id_;

        ++next_template_id_;

        return id;
    }

  private:
    inline static SizeT next_template_id_{0};
};

// In each page:
inline static const SizeT page_template_id_{SiteCommon::GetNextTemplateID()};
```

### Root templates and sub-templates

A template is not permanently a "root" or a "sub-template". The distinction is how it is used in a particular render operation. Rendering starts at the root template, and any template selected through `{st:...}` is a sub-template for that render.

```txt
GenericPage        <- root: rendering starts here
    |
    +-- HomePage   <- sub-template: selected from GenericPage
```

`HomePage` can also be the root template of another render, and a sub-template can contain `{st:...}` tags of its own.

### One output stream

A sub-template is not rendered into a temporary string and then copied into the parent. Conceptually, this:

```txt
render child
    -> temporary buffer
    -> copy child result into parent
```

is replaced by this:

```txt
render parent
    -> write parent output
    -> render child directly into the same stream
    -> continue parent output
```

With the layout from [Page composition](#page-composition), when `template_id` selects `AboutPage`, the renderer writes the header, enters the sub-template, writes the About content to the same stream, and continues with the footer.

This suits server-side HTTP rendering: an application can compose a whole response into one stream before the next stage of processing, such as compression.

### Shared data, independent loops

The parent and its sub-templates render against the same `Value` object. If the parent resolves `{var:Lang[SiteName]}` and then reaches `{st:template_id}`, the selected sub-template can resolve the same data. Nothing is copied into a second value tree.

Loop state is separate. Each sub-template render receives its own loop context, so **a sub-template does not see the loop variable of the loop that contains its `{st:...}` tag**. It can read the shared data and run loops of its own.

```txt
<loop set="items" value="item">[{st:row}]</loop>
```

If the `row` sub-template contains `{var:item[name]}`, `item` does not resolve there, and the tag is written literally. Keep whatever a sub-template needs in the shared render data, and let the sub-template loop over that data itself.

### Nested sub-templates

Sub-template rendering is recursive. A selected sub-template may contain another `{st:...}` tag:

```html
<!-- GenericPage -->
<main>
    {st:template_id}
</main>
```

```html
<!-- SignInPage -->
<section>
    {st:form_id}
</section>
```

```html
<!-- SignInForm -->
<form>
    {st:authentication_control}
</form>
```

The render tree becomes:

```txt
GenericPage
    |
    +-- template_id -> SignInPage
                    |
                    +-- form_id -> SignInForm
                                      |
                                      +-- authentication_control -> PasskeyForm
```

Every template in the tree contributes to the same output stream. Sub-templates give you a small composition system without a separate layout language.

### Invalid or missing template IDs

> [!NOTE]
> If the value referenced by `{st:...}` is missing, is not a number, or is an ID with no available template, Qentem does not substitute any template. It writes the original tag to the output literally, and never accesses an out-of-range template entry.

With `{st:template_id}` in a template, each of these leaves `{st:template_id}` in the output: no `template_id` key, `template_id` set to `"abc"`, and `template_id` set to an ID beyond the available templates.

### Available templates

The renderer receives a collection of template definitions, `sub_templates`, used to resolve `{st:...}`. This is the **available set for the current render**, not the application's full template list. It only needs the templates that the render can actually reach.

If the root template contains `{st:template_id}` and `template_id` can only select `HomePage` or `AboutPage`, those two definitions are enough. Because a sub-template can select further templates, the set must include everything reachable through any selection path.

### Template cache

Template parsing is cached separately from the render data. A `TemplateData` object describes a template by its source content, length, and ID. The matching `TemplateDataCache` stores that source information together with the parsed tags.

```txt
TemplateData
    |
    +-- Content
    +-- Length
    +-- ID
          |
          v
TemplateDataCache[ID]
    |
    +-- Content
    +-- Length
    +-- Parsed Tags
```

A template's tags are parsed the first time it is needed and stored in the cache. Later renders reuse the parsed representation instead of parsing again. This matters most for sub-templates, because the same page component can be rendered repeatedly across requests while keeping its parsed form.

`TemplateData` does not own its content. The source text must stay valid for as long as the cache entry is used.

### Complete example

```cpp
#include "Qentem/JSON.hpp"
#include "Qentem/Template.hpp"

enum struct TemplatesID : unsigned {
    GenericPage,
    HomePage,
    AboutPage
};

int main() {
    using namespace Qentem;
    using TemplateDataChar = TemplateData<char>;

    StringStream<char> stream{};
    Array<TemplateDataCache<char>> templates_cache{};
    Value<char> value{};

    constexpr const char *generic_template = R"(
<html>
<body>
    <main id="container">{st:template_id}</main>
</body>
</html>
)";

    constexpr const char *home_template = R"(
<div>home page content</div>
)";

    constexpr const char *about_template = R"(
<div>about page content</div>
)";

    TemplateDataChar generic{
        generic_template,
        StringUtils::Count(generic_template),
        static_cast<unsigned>(TemplatesID::GenericPage)
    };

    // Only templates that may be reached by this render need to be supplied.
    // The application's entire template set is not required.
    TemplateDataChar sub_templates[2] = {
        {
            home_template,
            StringUtils::Count(home_template),
            static_cast<unsigned>(TemplatesID::HomePage)
        },
        {
            about_template,
            StringUtils::Count(about_template),
            static_cast<unsigned>(TemplatesID::AboutPage)
        }
    };

    constexpr unsigned sub_templates_count =
        sizeof(sub_templates) / sizeof(TemplateDataChar);

    // Render HomePage through GenericPage.
    value["template_id"] = static_cast<unsigned>(TemplatesID::HomePage);

    Template::Render(
        stream,
        templates_cache,
        value,
        &generic,
        sub_templates,
        sub_templates_count
    );

    // `stream` now holds the HomePage result: send, compress, or print it here.
    stream.Clear();

    // Render AboutPage through the SAME GenericPage.
    value["template_id"] = static_cast<unsigned>(TemplatesID::AboutPage);

    Template::Render(
        stream,
        templates_cache,
        value,
        &generic,
        sub_templates,
        sub_templates_count
    );
}
```

The first render produces:

```html

<html>
<body>
    <main id="container">
<div>home page content</div>
</main>
</body>
</html>
```

The leading and trailing newlines come from the raw string literals. The second render produces the same document with `about page content`.

The root template never changes; only the render data does. The same parent hosts different sub-templates without ever producing an intermediate `PageContent` string.

**`Template::Render` parameters**

| Parameter | Meaning |
|-----------|---------|
| `stream` | The output stream the result is written to. |
| `templates_cache` | The parsed-template cache, indexed by template ID. Reuse it across renders. |
| `value` | The render data, shared by the root template and all sub-templates. |
| `&generic` | The `TemplateData` of the root template. |
| `sub_templates` | Optional. The `TemplateData` array of templates that may be reached. |
| `sub_templates_count` | Optional. The number of entries in `sub_templates`. |

### Page composition

Sub-templates suit applications with a common page layout. A traditional composition renders the page into a temporary buffer and then hands that buffer to the layout:

```txt
About.html -> temporary buffer -> PageContent -> GeneralPage.html -> final response
```

With sub-templates, the layout selects the page and the page renders into the same stream:

```txt
GeneralPage.html
    |
    +-- {st:PageName}
             |
             v
        About.html -> same output stream
```

The page-specific template stays a normal template, and the generic template serves as the response shell:

```html
<!DOCTYPE html>
<html lang="{var:Lang[LanguageCode]}" dir="{var:Lang[Direction]}">
<head>
    <title>{var:Lang[SiteName]} {if case="{var:SubPageTitle}" true="- {var:SubPageTitle}"}</title>
</head>
<body>
    <header>...</header>

    <main id="container">{st:PageName}</main>

    <footer>...</footer>
</body>
</html>
```

The application chooses the page through the render data. `PageName` holds the ID of `AboutPage`, or of `SignInPage`, and the layout stays unchanged. No separate `PageContent` value is needed to bridge one render into another.

Good candidates for sub-templates:

- Page bodies selected by a route.
- Sign-in, sign-up, and account pages that share one site layout.
- Sections that themselves select nested templates.
- Different response bodies that share one document shell.

Keep each sub-template a meaningful rendering unit. The feature is for composition, not for turning every HTML element into its own template file.

---

## Best practices

- Use `{var:...}` for all browser-visible data so it is escaped. Use `{raw:...}` only with trusted, validated HTML.
- Treat a literal tag in the output, such as `{var:name}`, as a sign of a missing key.
- Prefer a single `{math:...}` expression over a chain of nested `<if>` blocks when the logic is arithmetic or boolean.
- Use `{st:...}` when a value selects a template, instead of rendering a child into a temporary string and inserting it with `{raw:...}`.
- Use one generic root template when several pages share a document structure.
- Assign template IDs sequentially from zero, and keep them stable within the set used by a render.
- Supply only the templates a render can reach.
- Remember that parent and sub-template renders share one `Value` object, but a sub-template cannot see its parent's loop variable.
- Use `{svar:...}` to keep string formatting short.
- Give loop variables descriptive names, especially in nested loops.

---

## Further reading

- [Qentem-Engine](https://github.com/HaniAmmar/Qentem-Engine): source code and changelogs.
- [Examples](https://github.com/HaniAmmar/Qentem-Engine/tree/main/Examples): practical usage and template composition.
- `Examples/Template/Template15.cpp`: grouping and sorting loops.
- `Examples/Template/Template19.cpp`: dynamic sub-template selection with cached rendering.
