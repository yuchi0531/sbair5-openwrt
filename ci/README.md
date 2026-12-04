# GitHub Actions workflow (optional)

`build-workflow.yml` is the upstream GitHub Actions definition, kept here
because pushing workflow files to GitHub requires the `workflow` OAuth scope.
To enable Actions:

```
gh auth refresh -h github.com -s workflow
mkdir -p .github/workflows
cp ci/build-workflow.yml .github/workflows/build.yml
git add .github/workflows/build.yml && git commit -m "ci: enable workflow" && git push
```
