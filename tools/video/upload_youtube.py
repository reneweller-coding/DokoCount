"""Uploads the trailer and the gameplay video to YouTube with the texts of work/video/youtube.json (YouTube Data API
v3, OAuth as an installed app: the owner approves the sign-in in the browser once; the token stays in work/video).

    python tools/video/upload_youtube.py <client_secret.json> [trailer] [gameplay] [--private]

The trailer notifies the channel's subscribers, the gameplay video does not. Writes the video ids into
work/video/youtube_ids.json and prints the links.
"""
import json
import os
import sys

from google.auth.transport.requests import Request
from google.oauth2.credentials import Credentials
from google_auth_oauthlib.flow import InstalledAppFlow
from googleapiclient.discovery import build
from googleapiclient.http import MediaFileUpload

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VIDEO = os.path.join(ROOT, 'work', 'video')
SCOPES = ['https://www.googleapis.com/auth/youtube.upload', 'https://www.googleapis.com/auth/youtube']
GAMING = '20'


def service(secret):
    """The YouTube API client, signing in once in the browser."""
    token = os.path.join(VIDEO, 'youtube_token.json')
    creds = Credentials.from_authorized_user_file(token, SCOPES) if os.path.exists(token) else None
    if creds and creds.expired and creds.refresh_token:
        creds.refresh(Request())
    if not creds or not creds.valid:
        creds = InstalledAppFlow.from_client_secrets_file(secret, SCOPES).run_local_server(port=0, open_browser=True)
    with open(token, 'w', encoding='utf-8') as f:
        f.write(creds.to_json())
    return build('youtube', 'v3', credentials=creds)


def upload(yt, meta, notify, private):
    """One video with its thumbnail; returns its id."""
    body = {'snippet': {'title': meta['title'], 'description': meta['description'], 'tags': meta['tags'],
                        'categoryId': GAMING, 'defaultLanguage': 'de', 'defaultAudioLanguage': 'de'},
            'status': {'privacyStatus': 'private' if private else 'public', 'selfDeclaredMadeForKids': False,
                       'embeddable': True}}
    media = MediaFileUpload(os.path.join(VIDEO, meta['file']), mimetype='video/mp4', chunksize=8 << 20, resumable=True)
    request = yt.videos().insert(part='snippet,status', body=body, media_body=media, notifySubscribers=notify)
    response = None
    while response is None:
        status, response = request.next_chunk()
        if status:
            print('  %s: %d %%' % (meta['file'], int(status.progress() * 100)), flush=True)
    vid = response['id']
    try:
        yt.thumbnails().set(videoId=vid, media_body=MediaFileUpload(os.path.join(VIDEO, meta['thumbnail']),
                                                                     mimetype='image/jpeg')).execute()
    except Exception as e:  # thumbnails need a verified channel
        print('  thumbnail not set:', e)
    return vid


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    private = '--private' in sys.argv
    secret, which = args[0], args[1:] or ['trailer', 'gameplay']
    meta = json.load(open(os.path.join(VIDEO, 'youtube.json'), encoding='utf-8'))['videos']
    ids_path = os.path.join(VIDEO, 'youtube_ids.json')
    ids = json.load(open(ids_path, encoding='utf-8')) if os.path.exists(ids_path) else {}
    yt = service(secret)
    for name in which:
        if name in ids:
            print('%s already uploaded: https://youtu.be/%s' % (name, ids[name]))
            continue
        ids[name] = upload(yt, meta[name], notify=(name == 'trailer'), private=private)
        json.dump(ids, open(ids_path, 'w', encoding='utf-8'), indent=2)
        print('%s: https://youtu.be/%s' % (name, ids[name]), flush=True)


if __name__ == '__main__':
    main()
