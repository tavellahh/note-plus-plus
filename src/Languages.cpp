// This file is part of Note++, https://github.com/tavellahh/note-plus-plus
// Copyright (C) 2026 Hernan Tavella and the Note++ contributors
//
// Note++ is free software: you can redistribute it and/or modify it under the
// terms of the GNU General Public License as published by the Free Software
// Foundation, either version 3 of the License, or (at your option) any later
// version. It is distributed WITHOUT ANY WARRANTY; see the LICENSE file.
// Additional term (section 7b): see the NOTICE file.

#include "Languages.h"

#include <QFileInfo>

#include "SciLexer.h"

namespace
{

constexpr unsigned int rgb(int r, int g, int b)
{
    return static_cast<unsigned int>(r | (g << 8) | (b << 16));
}

// Palette shared by every language, so the same idea always looks the same.
const unsigned int Comment = rgb(0, 128, 0);
const unsigned int Keyword = rgb(0, 0, 255);
const unsigned int Type = rgb(128, 0, 255);
const unsigned int String = rgb(128, 128, 128);
const unsigned int Number = rgb(255, 128, 0);
const unsigned int Operator = rgb(0, 0, 128);
const unsigned int Preprocessor = rgb(128, 64, 0);
const unsigned int Attribute = rgb(255, 0, 0);
const unsigned int Heading = rgb(0, 0, 128);
const unsigned int Added = rgb(0, 128, 0);
const unsigned int Removed = rgb(200, 0, 0);

const char *CppKeywords =
    "alignas alignof and asm auto bool break case catch char char8_t char16_t "
    "char32_t class concept const consteval constexpr constinit const_cast "
    "continue co_await co_return co_yield decltype default delete do double "
    "dynamic_cast else enum explicit export extern false float for friend goto "
    "if inline int long mutable namespace new noexcept not nullptr operator or "
    "private protected public register reinterpret_cast requires return short "
    "signed sizeof static static_assert static_cast struct switch template this "
    "thread_local throw true try typedef typeid typename union unsigned using "
    "virtual void volatile wchar_t while";

const char *JavaScriptKeywords =
    "async await break case catch class const continue debugger default delete "
    "do else export extends false finally for from function if import in "
    "instanceof let new null of return static super switch this throw true try "
    "typeof undefined var void while with yield interface type enum implements "
    "private protected public readonly abstract as declare namespace";

const char *JavaKeywords =
    "abstract assert boolean break byte case catch char class const continue "
    "default do double else enum extends final finally float for goto if "
    "implements import instanceof int interface long native new null package "
    "private protected public record return short static strictfp super switch "
    "synchronized this throw throws transient true false try var void volatile while";

const char *CSharpKeywords =
    "abstract as base bool break byte case catch char checked class const continue "
    "decimal default delegate do double else enum event explicit extern false "
    "finally fixed float for foreach goto if implicit in int interface internal is "
    "lock long namespace new null object operator out override params private "
    "protected public readonly record ref return sbyte sealed short sizeof "
    "stackalloc static string struct switch this throw true try typeof uint ulong "
    "unchecked unsafe ushort using var virtual void volatile while async await";

const char *SwiftKeywords =
    "actor any as associatedtype async await break case catch class continue "
    "default defer deinit do else enum extension fallthrough false fileprivate "
    "for func guard if import in init inout internal is lazy let mutating nil "
    "nonisolated open operator override private protocol public repeat rethrows "
    "return self Self some static struct subscript super switch throw throws "
    "true try typealias var weak where while";

const char *GoKeywords =
    "break case chan const continue default defer else fallthrough for func go "
    "goto if import interface map package range return select struct switch type "
    "var true false nil";

const char *RustKeywords =
    "as async await break const continue crate dyn else enum extern false fn for "
    "if impl in let loop match mod move mut pub ref return self Self static "
    "struct super trait true type unsafe use where while";

const char *PythonKeywords =
    "False None True and as assert async await break class continue def del elif "
    "else except finally for from global if import in is lambda nonlocal not or "
    "pass raise return try while with yield match case";

const char *BashKeywords =
    "if then else elif fi case esac for select while until do done in function "
    "time return exit break continue local export readonly declare unset shift "
    "source alias echo printf read set test";

const char *SqlKeywords =
    "select from where and or not insert into values update set delete create "
    "table view index drop alter add column primary key foreign references join "
    "inner left right outer full on as group by order having limit offset union "
    "all distinct case when then else end null is in between like exists begin "
    "commit rollback transaction declare procedure function returns return";

const char *LuaKeywords =
    "and break do else elseif end false for function goto if in local nil not or "
    "repeat return then true until while";

QList<StyleSpec> cFamilyStyles()
{
    return {
        {SCE_C_COMMENT, Comment, false, true},
        {SCE_C_COMMENTLINE, Comment, false, true},
        {SCE_C_COMMENTDOC, Comment, false, true},
        {SCE_C_COMMENTLINEDOC, Comment, false, true},
        {SCE_C_NUMBER, Number},
        {SCE_C_WORD, Keyword, true},
        {SCE_C_WORD2, Type},
        {SCE_C_STRING, String},
        {SCE_C_CHARACTER, String},
        {SCE_C_STRINGRAW, String},
        {SCE_C_VERBATIM, String},
        {SCE_C_OPERATOR, Operator, true},
        {SCE_C_PREPROCESSOR, Preprocessor},
    };
}

Language cFamily(const QString &name, const QStringList &extensions, const char *keywords)
{
    Language language;
    language.name = name;
    language.extensions = extensions;
    language.lexer = "cpp";
    language.lineComment = QStringLiteral("//");
    language.keywords = {{0, keywords}};
    language.styles = cFamilyStyles();
    return language;
}

QList<Language> buildLanguages()
{
    QList<Language> list;

    Language text;
    text.name = QStringLiteral("Plain Text");
    text.extensions = {"txt", "text", "log"};
    list << text;

    list << cFamily("C / C++", {"c", "h", "cc", "cpp", "cxx", "hpp", "hh", "hxx", "m", "mm"}, CppKeywords);
    list << cFamily("C#", {"cs"}, CSharpKeywords);
    list << cFamily("Java", {"java", "kt", "kts", "gradle"}, JavaKeywords);
    list << cFamily("JavaScript", {"js", "mjs", "cjs", "jsx", "ts", "tsx"}, JavaScriptKeywords);
    list << cFamily("Swift", {"swift"}, SwiftKeywords);
    list << cFamily("Go", {"go"}, GoKeywords);

    Language rust;
    rust.name = QStringLiteral("Rust");
    rust.extensions = {"rs"};
    rust.lexer = "rust";
    rust.lineComment = QStringLiteral("//");
    rust.keywords = {{0, RustKeywords}};
    rust.styles = {
        {SCE_RUST_COMMENTBLOCK, Comment, false, true},
        {SCE_RUST_COMMENTLINE, Comment, false, true},
        {SCE_RUST_COMMENTBLOCKDOC, Comment, false, true},
        {SCE_RUST_COMMENTLINEDOC, Comment, false, true},
        {SCE_RUST_NUMBER, Number},
        {SCE_RUST_WORD, Keyword, true},
        {SCE_RUST_STRING, String},
        {SCE_RUST_CHARACTER, String},
        {SCE_RUST_OPERATOR, Operator, true},
        {SCE_RUST_MACRO, Preprocessor},
    };
    list << rust;

    Language python;
    python.name = QStringLiteral("Python");
    python.extensions = {"py", "pyw", "pyi"};
    python.lexer = "python";
    python.lineComment = QStringLiteral("#");
    python.keywords = {{0, PythonKeywords}};
    python.styles = {
        {SCE_P_COMMENTLINE, Comment, false, true},
        {SCE_P_COMMENTBLOCK, Comment, false, true},
        {SCE_P_NUMBER, Number},
        {SCE_P_STRING, String},
        {SCE_P_CHARACTER, String},
        {SCE_P_TRIPLE, String},
        {SCE_P_TRIPLEDOUBLE, String},
        {SCE_P_WORD, Keyword, true},
        {SCE_P_CLASSNAME, Type, true},
        {SCE_P_DEFNAME, Type},
        {SCE_P_OPERATOR, Operator, true},
        {SCE_P_DECORATOR, Preprocessor},
    };
    list << python;

    Language markup;
    markup.lexer = "hypertext";
    markup.blockStart = QStringLiteral("<!--");
    markup.blockEnd = QStringLiteral("-->");
    markup.styles = {
        {SCE_H_TAG, Keyword},
        {SCE_H_TAGUNKNOWN, Keyword},
        {SCE_H_TAGEND, Keyword},
        {SCE_H_ATTRIBUTE, Attribute},
        {SCE_H_ATTRIBUTEUNKNOWN, Attribute},
        {SCE_H_NUMBER, Number},
        {SCE_H_DOUBLESTRING, String},
        {SCE_H_SINGLESTRING, String},
        {SCE_H_COMMENT, Comment, false, true},
        {SCE_H_ENTITY, Preprocessor},
        {SCE_H_XMLSTART, Preprocessor},
        {SCE_H_XMLEND, Preprocessor},
        {SCE_H_CDATA, String},
    };

    Language html = markup;
    html.name = QStringLiteral("HTML");
    html.extensions = {"html", "htm", "xhtml", "vue"};
    list << html;

    Language xml = markup;
    xml.name = QStringLiteral("XML");
    xml.extensions = {"xml", "xsd", "xsl", "xslt", "wsdl", "plist", "svg", "csproj", "pom", "dwl"};
    xml.lexer = "xml";
    list << xml;

    Language css;
    css.name = QStringLiteral("CSS");
    css.extensions = {"css", "qss", "scss", "less"};
    css.lexer = "css";
    css.blockStart = QStringLiteral("/*");
    css.blockEnd = QStringLiteral("*/");
    css.styles = {
        {SCE_CSS_TAG, Keyword, true},
        {SCE_CSS_CLASS, Type},
        {SCE_CSS_ID, Type},
        {SCE_CSS_IDENTIFIER, Attribute},
        {SCE_CSS_VALUE, Operator},
        {SCE_CSS_COMMENT, Comment, false, true},
        {SCE_CSS_OPERATOR, Operator, true},
        {SCE_CSS_DOUBLESTRING, String},
        {SCE_CSS_SINGLESTRING, String},
    };
    list << css;

    Language json;
    json.name = QStringLiteral("JSON");
    json.extensions = {"json", "jsonc", "geojson"};
    json.lexer = "json";
    json.lineComment = QStringLiteral("//");
    json.keywords = {{0, "true false null"}};
    json.styles = {
        {SCE_JSON_NUMBER, Number},
        {SCE_JSON_STRING, String},
        {SCE_JSON_PROPERTYNAME, Keyword},
        {SCE_JSON_KEYWORD, Type, true},
        {SCE_JSON_OPERATOR, Operator, true},
        {SCE_JSON_LINECOMMENT, Comment, false, true},
        {SCE_JSON_BLOCKCOMMENT, Comment, false, true},
    };
    list << json;

    Language yaml;
    yaml.name = QStringLiteral("YAML");
    yaml.extensions = {"yaml", "yml"};
    yaml.lexer = "yaml";
    yaml.lineComment = QStringLiteral("#");
    yaml.keywords = {{0, "true false yes no null"}};
    yaml.styles = {
        {SCE_YAML_COMMENT, Comment, false, true},
        {SCE_YAML_IDENTIFIER, Keyword},
        {SCE_YAML_KEYWORD, Type, true},
        {SCE_YAML_NUMBER, Number},
        {SCE_YAML_DOCUMENT, Preprocessor, true},
        {SCE_YAML_OPERATOR, Operator, true},
    };
    list << yaml;

    Language properties;
    properties.name = QStringLiteral("Properties / INI");
    properties.extensions = {"ini", "cfg", "conf", "properties", "toml", "env", "editorconfig"};
    properties.lexer = "props";
    properties.lineComment = QStringLiteral("#");  // valid in .properties, .toml, .env, .conf and most .ini
    properties.styles = {
        {SCE_PROPS_COMMENT, Comment, false, true},
        {SCE_PROPS_SECTION, Keyword, true},
        {SCE_PROPS_ASSIGNMENT, Operator, true},
        {SCE_PROPS_KEY, Type},
        {SCE_PROPS_DEFVAL, Preprocessor},
    };
    list << properties;

    Language bash;
    bash.name = QStringLiteral("Shell");
    bash.extensions = {"sh", "bash", "zsh", "command"};
    bash.fileNames = {".zshrc", ".bashrc", ".bash_profile", ".zprofile", ".profile"};
    bash.lexer = "bash";
    bash.lineComment = QStringLiteral("#");
    bash.keywords = {{0, BashKeywords}};
    bash.styles = {
        {SCE_SH_COMMENTLINE, Comment, false, true},
        {SCE_SH_NUMBER, Number},
        {SCE_SH_WORD, Keyword, true},
        {SCE_SH_STRING, String},
        {SCE_SH_CHARACTER, String},
        {SCE_SH_OPERATOR, Operator, true},
        {SCE_SH_SCALAR, Type},
        {SCE_SH_PARAM, Type},
        {SCE_SH_BACKTICKS, Preprocessor},
    };
    list << bash;

    Language sql;
    sql.name = QStringLiteral("SQL");
    sql.extensions = {"sql"};
    sql.lexer = "sql";
    sql.lineComment = QStringLiteral("--");
    sql.keywords = {{0, SqlKeywords}};
    sql.styles = {
        {SCE_SQL_COMMENT, Comment, false, true},
        {SCE_SQL_COMMENTLINE, Comment, false, true},
        {SCE_SQL_NUMBER, Number},
        {SCE_SQL_WORD, Keyword, true},
        {SCE_SQL_STRING, String},
        {SCE_SQL_CHARACTER, String},
        {SCE_SQL_OPERATOR, Operator, true},
    };
    list << sql;

    Language lua;
    lua.name = QStringLiteral("Lua");
    lua.extensions = {"lua"};
    lua.lexer = "lua";
    lua.lineComment = QStringLiteral("--");
    lua.keywords = {{0, LuaKeywords}};
    lua.styles = {
        {SCE_LUA_COMMENT, Comment, false, true},
        {SCE_LUA_COMMENTLINE, Comment, false, true},
        {SCE_LUA_NUMBER, Number},
        {SCE_LUA_WORD, Keyword, true},
        {SCE_LUA_STRING, String},
        {SCE_LUA_CHARACTER, String},
        {SCE_LUA_LITERALSTRING, String},
        {SCE_LUA_OPERATOR, Operator, true},
    };
    list << lua;

    Language markdown;
    markdown.name = QStringLiteral("Markdown");
    markdown.extensions = {"md", "markdown", "mdown"};
    markdown.lexer = "markdown";
    markdown.blockStart = QStringLiteral("<!--");
    markdown.blockEnd = QStringLiteral("-->");
    markdown.styles = {
        {SCE_MARKDOWN_HEADER1, Heading, true},
        {SCE_MARKDOWN_HEADER2, Heading, true},
        {SCE_MARKDOWN_HEADER3, Heading, true},
        {SCE_MARKDOWN_HEADER4, Heading, true},
        {SCE_MARKDOWN_HEADER5, Heading, true},
        {SCE_MARKDOWN_HEADER6, Heading, true},
        {SCE_MARKDOWN_STRONG1, Operator, true},
        {SCE_MARKDOWN_STRONG2, Operator, true},
        {SCE_MARKDOWN_EM1, Operator, false, true},
        {SCE_MARKDOWN_EM2, Operator, false, true},
        {SCE_MARKDOWN_CODE, Preprocessor},
        {SCE_MARKDOWN_CODE2, Preprocessor},
        {SCE_MARKDOWN_CODEBK, Preprocessor},
        {SCE_MARKDOWN_LINK, Keyword},
        {SCE_MARKDOWN_ULIST_ITEM, Number},
        {SCE_MARKDOWN_OLIST_ITEM, Number},
    };
    list << markdown;

    Language makefile;
    makefile.name = QStringLiteral("Makefile");
    makefile.extensions = {"mk", "mak"};
    makefile.fileNames = {"makefile", "gnumakefile"};
    makefile.lexer = "makefile";
    makefile.lineComment = QStringLiteral("#");
    makefile.styles = {
        {SCE_MAKE_COMMENT, Comment, false, true},
        {SCE_MAKE_PREPROCESSOR, Preprocessor},
        {SCE_MAKE_IDENTIFIER, Type},
        {SCE_MAKE_OPERATOR, Operator, true},
        {SCE_MAKE_TARGET, Keyword, true},
    };
    list << makefile;

    Language diff;
    diff.name = QStringLiteral("Diff");
    diff.extensions = {"diff", "patch"};
    diff.lexer = "diff";
    diff.styles = {
        {SCE_DIFF_COMMENT, Comment, false, true},
        {SCE_DIFF_COMMAND, Keyword, true},
        {SCE_DIFF_HEADER, Heading, true},
        {SCE_DIFF_POSITION, Type},
        {SCE_DIFF_DELETED, Removed},
        {SCE_DIFF_ADDED, Added},
    };
    list << diff;

    return list;
}

} // namespace

const QList<Language> &Languages::all()
{
    static const QList<Language> languages = buildLanguages();
    return languages;
}

const Language *Languages::plainText()
{
    return &all().first();
}

const Language *Languages::forFile(const QString &fileName)
{
    const QFileInfo info(fileName);
    const QString name = info.fileName().toLower();
    const QString suffix = info.suffix().toLower();

    for (const Language &language : all()) {
        if (language.fileNames.contains(name)) {
            return &language;
        }
    }

    if (!suffix.isEmpty()) {
        for (const Language &language : all()) {
            if (language.extensions.contains(suffix)) {
                return &language;
            }
        }
    }

    return plainText();
}

const Language *Languages::byName(const QString &name)
{
    for (const Language &language : all()) {
        if (language.name == name) {
            return &language;
        }
    }
    return plainText();
}
