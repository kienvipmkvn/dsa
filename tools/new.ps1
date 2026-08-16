<#
.SYNOPSIS
    Scaffolds a data-structure/algorithm implementation plus its test, in one or more languages.

.EXAMPLE
    .\tools\new.ps1 merge-sort              # C# (default): implementation + xunit test
    .\tools\new.ps1 merge-sort cs,py        # C# + Python
    .\tools\new.ps1 trie go -Open           # Go, opened in VS Code
    .\tools\new.ps1 -List sort              # find catalog slugs matching "sort"

.NOTES
    Languages: cs, cpp, py, js, java, go
#>
[CmdletBinding(DefaultParameterSetName = 'New')]
param(
    [Parameter(Mandatory = $true, Position = 0, ParameterSetName = 'New')]
    [string]$Slug,

    [Parameter(Position = 1, ParameterSetName = 'New')]
    [string[]]$Lang = @('cs'),

    [Parameter(ParameterSetName = 'New')]
    [switch]$Open,

    [Parameter(ParameterSetName = 'New')]
    [switch]$Force,

    [Parameter(Mandatory = $true, ParameterSetName = 'List')]
    [string]$List
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot

# Windows PowerShell's `Set-Content -Encoding utf8` emits a BOM, which javac and a
# few other tools reject outright. Always write UTF-8 without one.
$utf8NoBom = New-Object System.Text.UTF8Encoding($false)
function Write-TextFile([string]$Path, [string]$Text) {
    [System.IO.File]::WriteAllText($Path, $Text.TrimEnd() + [Environment]::NewLine, $utf8NoBom)
}

# ---------- catalog ----------
$items = @()
foreach ($line in (Get-Content (Join-Path $PSScriptRoot 'catalog.txt'))) {
    if ($line -match '^\s*(#|$)') { continue }
    $f = $line.Split('|')
    $items += [pscustomobject]@{ Slug = $f[0]; Title = $f[1]; Topic = $f[2]; Kind = $f[3] }
}

if ($PSCmdlet.ParameterSetName -eq 'List') {
    $items |
        Where-Object { $_.Slug -like "*$List*" -or $_.Title -like "*$List*" -or $_.Topic -like "*$List*" } |
        Format-Table Slug, Title, Topic -AutoSize
    return
}

$entry = $items | Where-Object { $_.Slug -eq $Slug } | Select-Object -First 1
if (-not $entry) {
    Write-Host "'$Slug' is not in the catalog. Close matches:" -ForegroundColor Yellow
    $items | Where-Object { $_.Slug -like "*$Slug*" } | Format-Table Slug, Title, Topic -AutoSize
    throw "Unknown slug '$Slug'. Run: .\tools\new.ps1 -List <text>"
}

# ---------- derive every name shape we need ----------
function ConvertTo-Pascal([string]$s) {
    ($s.Split('-') | ForEach-Object {
        if ($_.Length -eq 0) { '' } else { $_.Substring(0, 1).ToUpper() + $_.Substring(1) }
    }) -join ''
}

$slug      = $entry.Slug
$title     = $entry.Title
$topic     = $entry.Topic                                   # 11-sorting
$topicName = $topic -replace '^\d+-', ''                    # sorting
$topicNs   = ConvertTo-Pascal $topicName                    # Sorting
$topicPkg  = 't' + ($topic -replace '-', '_')               # t11_sorting  (valid Java/Python identifier)
$goPkg     = $topicName -replace '-', ''                    # sorting
$Pascal    = ConvertTo-Pascal $slug                         # MergeSort
$snake     = $slug -replace '-', '_'                        # merge_sort
$camel     = $Pascal.Substring(0, 1).ToLower() + $Pascal.Substring(1)

$banner = "$title  [$($entry.Kind)]"

# Data structures are instantiable types; algorithms are stateless helpers.
$isStructure = $entry.Kind -eq 'structure'
if ($isStructure) {
    $csClass = "public class $Pascal"
    $javaClass = "public class $Pascal {"
    $pyStub = "class $Pascal :`n    # TODO: implement.`n    pass" -replace ' :', ':'
}
else {
    $csClass = "public static class $Pascal"
    $javaClass = "public final class $Pascal {`n    private $Pascal() {}`n"
    $pyStub = '# TODO: implement.'
}

# ---------- per-language implementation + test ----------
$specs = @{
    'cs' = @(
        @{ Path = "csharp\Dsa\$topic\$Pascal.cs"; Body = @"
// $banner
//
// Idea:
// Time:  O(?)   Space: O(?)

namespace Dsa.$topicNs;

$csClass
{
    // TODO: implement.
}
"@ },
        @{ Path = "csharp\Dsa.Tests\$topic\${Pascal}Tests.cs"; Body = @"
using Dsa.$topicNs;

namespace Dsa.Tests.$topicNs;

public class ${Pascal}Tests
{
    [Fact(Skip = "TODO: write tests for $title")]
    public void Placeholder()
    {
    }
}
"@ }
    )
    'cpp' = @(
        @{ Path = "cpp\$topic\$slug.hpp"; Body = @"
// $banner
//
// Idea:
// Time:  O(?)   Space: O(?)
#pragma once

#include <vector>

namespace dsa {

// TODO: implement.

} // namespace dsa
"@ },
        @{ Path = "cpp\$topic\$slug.test.cpp"; Body = @"
#include "$slug.hpp"
#include "../check.hpp"

int main() {
    // TODO: write tests for $title
    check::skip("$title");
    return check::report();
}
"@ }
    )
    'py' = @(
        @{ Path = "python\dsa\$topicPkg\$snake.py"; Body = @"
"""$banner

Idea:
Time:  O(?)   Space: O(?)
"""


$pyStub
"@ },
        @{ Path = "python\dsa\$topicPkg\test_$snake.py"; Body = @"
import unittest

from dsa.$topicPkg.$snake import *  # noqa: F403


class ${Pascal}Test(unittest.TestCase):
    @unittest.skip("TODO: write tests for $title")
    def test_placeholder(self):
        pass


if __name__ == "__main__":
    unittest.main()
"@ }
    )
    'js' = @(
        @{ Path = "javascript\$topic\$slug.js"; Body = @"
// $banner
//
// Idea:
// Time:  O(?)   Space: O(?)

// TODO: implement.

module.exports = {};
"@ },
        @{ Path = "javascript\$topic\$slug.test.js"; Body = @"
const { test } = require('node:test');
const assert = require('node:assert');

const {} = require('./$slug');

test.skip('TODO: write tests for $title', () => {
  assert.ok(true);
});
"@ }
    )
    'java' = @(
        @{ Path = "java\src\dsa\$topicPkg\$Pascal.java"; Body = @"
// $banner
//
// Idea:
// Time:  O(?)   Space: O(?)

package dsa.$topicPkg;

$javaClass
    // TODO: implement.
}
"@ },
        @{ Path = "java\src\dsa\$topicPkg\${Pascal}Test.java"; Body = @"
package dsa.$topicPkg;

import dsa.Check;

public class ${Pascal}Test {
    public static void main(String[] args) {
        // TODO: write tests for $title
        Check.skip("$title");
        System.exit(Check.report());
    }
}
"@ }
    )
    'go' = @(
        @{ Path = "go\$topic\$snake.go"; Body = @"
// $banner
//
// Idea:
// Time:  O(?)   Space: O(?)

package $goPkg

// TODO: implement.
"@ },
        @{ Path = "go\$topic\${snake}_test.go"; Body = @"
package $goPkg

import "testing"

func Test$Pascal(t *testing.T) {
    t.Skip("TODO: write tests for $title")
}
"@ }
    )
}

# Python needs __init__.py all the way down for `python -m unittest discover` to work.
function Initialize-PythonPackages([string]$leafDir) {
    $current = $leafDir
    $stop = Join-Path $root 'python'
    while ($current -and $current.StartsWith($stop) -and $current -ne $stop) {
        $init = Join-Path $current '__init__.py'
        if (-not (Test-Path $init)) { Write-TextFile $init '' }
        $current = Split-Path -Parent $current
    }
}

# ---------- write ----------
foreach ($l in $Lang) {
    $key = $l.ToLower()
    if (-not $specs.ContainsKey($key)) {
        Write-Warning "Unknown language '$l'. Use: cs, cpp, py, js, java, go"
        continue
    }

    foreach ($file in $specs[$key]) {
        $target = Join-Path $root $file.Path
        $dir = Split-Path -Parent $target
        if (-not (Test-Path $dir)) { New-Item -ItemType Directory -Path $dir -Force | Out-Null }
        if ($key -eq 'py') { Initialize-PythonPackages $dir }

        if ((Test-Path $target) -and -not $Force) {
            Write-Host "exists  $($file.Path)" -ForegroundColor DarkYellow
        }
        else {
            Write-TextFile $target $file.Body
            Write-Host "created $($file.Path)" -ForegroundColor Green
        }

        if ($Open) { & code $target }
    }
}

Write-Host ""
Write-Host $banner
Write-Host "topic: $topic" -ForegroundColor Cyan
