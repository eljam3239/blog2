import markdown
import os
import shutil



md = markdown.Markdown();
#print(os.listdir('posts'))
for post in os.listdir('posts'):
    with open(f'posts/{post}', 'r') as f:
        text = f.read()
        outputMD = md.convert(text)
        #print(outputMD)
        filename = post.split('.')[0]
        filePath = f'{filename}.html'
        with open(filePath, 'w') as g:
            g.write(outputMD)
            shutil.move(filePath, "./htmlPosts")
    md.reset()


#with open('test.md', 'r') as f:
#    text = f.read()
#    html = markdown.markdown(text)

#with open('test.html', 'w') as f:
#    f.write(html)



